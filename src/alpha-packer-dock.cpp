/*
 * OBS Alpha Packer - Dock Control Panel Implementation
 * Copyright (C) 2026 葵花fa (sunflowerfa)
 * https://github.com/sunflowerfa/alphaPacker
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "alpha-packer-dock.hpp"

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <util/config-file.h>

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QStyle>
#include <QThread>
#include <QApplication>

// Global pointer for signal callback access
static AlphaPackerDock *g_dock_instance = nullptr;

// External C functions from alpha-packer.c
extern "C" {
	extern const char *obs_module_text(const char *text);
	extern void alpha_packer_start_recording(const char *source_name,
	                                          const char *output_path,
	                                          const char *encoder_id,
	                                          int rate_control,
	                                          int bitrate,
	                                          int cqp,
	                                          int output_scale,
	                                          int fps_mode);
	extern void alpha_packer_stop_recording(void);
	extern void alpha_packer_begin_stop_recording(void);
	extern bool alpha_packer_is_output_active(void);
	extern void alpha_packer_finish_stop_recording(void);
	extern void alpha_packer_force_stop_output(void);
	extern bool alpha_packer_is_recording(void);
	extern uint64_t alpha_packer_get_record_time(void);
	extern int alpha_packer_get_frames_dropped(void);
	extern int alpha_packer_get_output_total_frames(void);
	extern uint64_t alpha_packer_get_total_bytes(void);
	extern uint32_t alpha_packer_get_skipped_frames(void);
	extern uint32_t alpha_packer_get_video_total_frames(void);
	extern const char *alpha_packer_get_fallback_encoder(const char *encoder_id,
	                                                      uint32_t packed_width,
	                                                      uint32_t packed_height);
}

// Source enumeration callback (used for both sources and scenes)
static bool enum_sources_proc(void *data, obs_source_t *source)
{
	QComboBox *combo = static_cast<QComboBox*>(data);
	uint32_t flags = obs_source_get_output_flags(source);

	// Only add video sources
	if ((flags & OBS_SOURCE_VIDEO) == 0)
		return true;

	const char *name = obs_source_get_name(source);
	if (name && *name)
		combo->addItem(QString::fromUtf8(name), QString::fromUtf8(name));

	return true;
}

// Helper: check if an encoder ID is hardware-based
static bool is_hw_encoder_id(const char *id)
{
	if (!id) return false;
	return strstr(id, "nvenc") != nullptr ||
	       strstr(id, "qsv") != nullptr ||
	       strstr(id, "amf") != nullptr ||
	       strstr(id, "videotoolbox") != nullptr ||
	       strstr(id, "com.apple") != nullptr ||
	       strstr(id, "prores") != nullptr;
}

// Signal handler callback for source create/destroy
static void source_signal_callback(void *data, calldata_t *cd)
{
	UNUSED_PARAMETER(cd);
	AlphaPackerDock *dock = static_cast<AlphaPackerDock*>(data);
	if (dock) {
		dock->notifySourceChanged();
	}
}

AlphaPackerDock::AlphaPackerDock(QWidget *parent)
	: QWidget(parent)
	, isRecording(false)
	, isStopping(false)
	, stopCheckCount(0)
	, recordStartTime(0)
	, lastBytes(0)
	, lastBytesTime(0)
{
	setupUI();
	loadSettings();

	// Set up timer for updating recording time
	updateTimer = new QTimer(this);
	connect(updateTimer, &QTimer::timeout, this, &AlphaPackerDock::updateRecordTime);

	// Set up timer for checking stop completion
	stopCheckTimer = new QTimer(this);
	connect(stopCheckTimer, &QTimer::timeout, this, &AlphaPackerDock::checkStopComplete);

	// Connect internal signal for thread-safe UI update
	connect(this, &AlphaPackerDock::sourceListNeedsRefresh,
	        this, &AlphaPackerDock::onSourceListNeedsRefresh,
	        Qt::QueuedConnection);

	// Register for source create/destroy signals
	signal_handler_t *handler = obs_get_signal_handler();
	if (handler) {
		signal_handler_connect(handler, "source_create", source_signal_callback, this);
		signal_handler_connect(handler, "source_destroy", source_signal_callback, this);
		signal_handler_connect(handler, "source_rename", source_signal_callback, this);
	}

	// Store global instance for cleanup
	g_dock_instance = this;

	// Refresh source list when sources change
	refreshSourceList();
}

AlphaPackerDock::~AlphaPackerDock()
{
	// Clear global instance
	g_dock_instance = nullptr;

	// Unregister signal handlers
	signal_handler_t *handler = obs_get_signal_handler();
	if (handler) {
		signal_handler_disconnect(handler, "source_create", source_signal_callback, this);
		signal_handler_disconnect(handler, "source_destroy", source_signal_callback, this);
		signal_handler_disconnect(handler, "source_rename", source_signal_callback, this);
	}

	saveSettings();
	if (updateTimer->isActive())
		updateTimer->stop();
	if (stopCheckTimer->isActive())
		stopCheckTimer->stop();
}

void AlphaPackerDock::setupUI()
{
	QVBoxLayout *mainLayout = new QVBoxLayout(this);
	mainLayout->setContentsMargins(8, 8, 8, 8);
	mainLayout->setSpacing(8);

	// Source selection
	QHBoxLayout *sourceLayout = new QHBoxLayout();
	QLabel *sourceLabel = new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Source")));
	sourceCombo = new QComboBox();
	sourceCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	connect(sourceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
	        this, &AlphaPackerDock::onSourceChanged);
	sourceLayout->addWidget(sourceLabel);
	sourceLayout->addWidget(sourceCombo);
	mainLayout->addLayout(sourceLayout);

	// Settings group
	QGroupBox *settingsGroup = new QGroupBox(QString::fromUtf8(obs_module_text("AlphaPacker.Source.Recording")));
	QVBoxLayout *settingsLayout = new QVBoxLayout(settingsGroup);

	// Output path
	QHBoxLayout *pathLayout = new QHBoxLayout();
	QLabel *pathLabel = new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.OutputPath")));
	outputPathEdit = new QLineEdit();
	outputPathEdit->setPlaceholderText(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.OutputPath")));
	browseButton = new QPushButton(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Browse")));
	connect(browseButton, &QPushButton::clicked, this, &AlphaPackerDock::onBrowseClicked);
	pathLayout->addWidget(pathLabel);
	pathLayout->addWidget(outputPathEdit, 1);
	pathLayout->addWidget(browseButton);
	settingsLayout->addLayout(pathLayout);

	// Encoder selection
	QHBoxLayout *encoderLayout = new QHBoxLayout();
	QLabel *encoderLabel = new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Encoder")));
	encoderCombo = new QComboBox();
	encoderCombo->addItem("[SW] x264", "obs_x264");

	// Add hardware encoders with [HW]/[SW] prefix (#17)
	const char *encoder_id = nullptr;
	size_t i = 0;
	while (obs_enum_encoder_types(i++, &encoder_id)) {
		if (!encoder_id)
			continue;

		uint32_t caps = obs_get_encoder_caps(encoder_id);
		if ((caps & OBS_ENCODER_CAP_DEPRECATED) != 0)
			continue;
		if ((caps & OBS_ENCODER_CAP_INTERNAL) != 0)
			continue;

		if (obs_get_encoder_type(encoder_id) != OBS_ENCODER_VIDEO)
			continue;

		if (strcmp(encoder_id, "obs_x264") == 0)
			continue;

		// Filter out slow software encoders unsuitable for real-time recording
		if (strcmp(encoder_id, "aom-av1") == 0 ||
		    strcmp(encoder_id, "svt-av1") == 0)
			continue;

		const char *name = obs_encoder_get_display_name(encoder_id);
		if (name && strstr(name, "Fallback"))
			continue;
		if (name) {
			QString prefix = is_hw_encoder_id(encoder_id) ? "[HW] " : "[SW] ";
			encoderCombo->addItem(prefix + QString::fromUtf8(name),
			                      QString::fromUtf8(encoder_id));
		}
	}

	encoderLayout->addWidget(encoderLabel);
	encoderLayout->addWidget(encoderCombo, 1);
	settingsLayout->addLayout(encoderLayout);

	// Rate control
	QHBoxLayout *rateLayout = new QHBoxLayout();
	QLabel *rateLabel = new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.RateControl")));
	rateControlCombo = new QComboBox();
	rateControlCombo->addItem("CBR", 0);
	rateControlCombo->addItem("VBR", 1);
	rateControlCombo->addItem("CQP", 2);
	rateControlCombo->setCurrentIndex(2); // Default to CQP
	connect(rateControlCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
	        this, &AlphaPackerDock::onRateControlChanged);
	rateLayout->addWidget(rateLabel);
	rateLayout->addWidget(rateControlCombo, 1);
	settingsLayout->addLayout(rateLayout);

	// Bitrate
	QHBoxLayout *bitrateLayout = new QHBoxLayout();
	bitrateLabel = new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Bitrate")));
	bitrateSpinBox = new QSpinBox();
	bitrateSpinBox->setRange(1000, 100000);
	bitrateSpinBox->setSingleStep(1000);
	bitrateSpinBox->setValue(20000);
	bitrateSpinBox->setSuffix(" Kbps");
	bitrateLayout->addWidget(bitrateLabel);
	bitrateLayout->addWidget(bitrateSpinBox, 1);
	settingsLayout->addLayout(bitrateLayout);

	// CQP
	QHBoxLayout *cqpLayout = new QHBoxLayout();
	cqpLabel = new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.CQP")));
	cqpSpinBox = new QSpinBox();
	cqpSpinBox->setRange(0, 51);
	cqpSpinBox->setValue(18);
	cqpLayout->addWidget(cqpLabel);
	cqpLayout->addWidget(cqpSpinBox, 1);
	settingsLayout->addLayout(cqpLayout);

	// Output scale (for high resolution performance)
	QHBoxLayout *scaleLayout = new QHBoxLayout();
	QLabel *scaleLabel = new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.OutputScale")));
	outputScaleCombo = new QComboBox();
	outputScaleCombo->addItem(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Scale.100")), 0);
	outputScaleCombo->addItem(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Scale.75")), 1);
	outputScaleCombo->addItem(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Scale.50")), 2);
	outputScaleCombo->addItem(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Scale.Auto")), 3);
	outputScaleCombo->setCurrentIndex(3); // Default to Auto
	scaleLayout->addWidget(scaleLabel);
	scaleLayout->addWidget(outputScaleCombo, 1);
	settingsLayout->addLayout(scaleLayout);

	// FPS mode (for encoding performance)
	QHBoxLayout *fpsLayout = new QHBoxLayout();
	QLabel *fpsLabel = new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.FpsMode")));
	fpsModeCombo = new QComboBox();
	fpsModeCombo->addItem(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Fps.Auto")), 0);
	fpsModeCombo->addItem(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Fps.30")), 1);
	fpsModeCombo->addItem(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Fps.60")), 2);
	fpsModeCombo->setCurrentIndex(0); // Default to Auto
	fpsLayout->addWidget(fpsLabel);
	fpsLayout->addWidget(fpsModeCombo, 1);
	settingsLayout->addLayout(fpsLayout);

	mainLayout->addWidget(settingsGroup);

	// Status display
	QGroupBox *statusGroup = new QGroupBox();
	QHBoxLayout *statusLayout = new QHBoxLayout(statusGroup);

	recordingIndicator = new QLabel();
	recordingIndicator->setFixedSize(16, 16);
	recordingIndicator->setStyleSheet("background-color: gray; border-radius: 8px;");

	statusLabel = new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Stopped")));
	statusLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

	timeLabel = new QLabel("00:00:00");
	timeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	timeLabel->setStyleSheet("font-family: monospace; font-size: 14px;");

	healthIndicator = new QLabel();
	healthIndicator->setFixedSize(16, 16);
	healthIndicator->setStyleSheet("background-color: gray; border-radius: 8px;");

	statusLayout->addWidget(recordingIndicator);
	statusLayout->addWidget(statusLabel);
	statusLayout->addStretch();
	statusLayout->addWidget(timeLabel);
	statusLayout->addWidget(healthIndicator);
	mainLayout->addWidget(statusGroup);

	// Stats group (collapsible)
	statsGroup = new QGroupBox(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Stats")));
	statsGroup->setCheckable(true);
	statsGroup->setChecked(true); // Expanded by default
	// Connect toggled signal to actually show/hide content (#13)
	connect(statsGroup, &QGroupBox::toggled, [this](bool on) {
		for (auto *child : statsGroup->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly))
			child->setVisible(on);
	});
	QGridLayout *statsLayout = new QGridLayout(statsGroup);
	statsLayout->setContentsMargins(8, 4, 8, 4);
	statsLayout->setVerticalSpacing(2);

	int row = 0;
	statsLayout->addWidget(new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Stats.Frames"))), row, 0);
	statsOutputFrames = new QLabel("-");
	statsOutputFrames->setAlignment(Qt::AlignRight);
	statsLayout->addWidget(statsOutputFrames, row, 1);
	row++;

	statsLayout->addWidget(new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Stats.Dropped"))), row, 0);
	statsDroppedFrames = new QLabel("-");
	statsDroppedFrames->setAlignment(Qt::AlignRight);
	statsLayout->addWidget(statsDroppedFrames, row, 1);
	row++;

	statsLayout->addWidget(new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Stats.Skipped"))), row, 0);
	statsSkippedFrames = new QLabel("-");
	statsSkippedFrames->setAlignment(Qt::AlignRight);
	statsLayout->addWidget(statsSkippedFrames, row, 1);
	row++;

	statsLayout->addWidget(new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Stats.FileSize"))), row, 0);
	statsFileSize = new QLabel("-");
	statsFileSize->setAlignment(Qt::AlignRight);
	statsLayout->addWidget(statsFileSize, row, 1);
	row++;

	statsLayout->addWidget(new QLabel(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Stats.Bitrate"))), row, 0);
	statsBitrate = new QLabel("-");
	statsBitrate->setAlignment(Qt::AlignRight);
	statsLayout->addWidget(statsBitrate, row, 1);

	mainLayout->addWidget(statsGroup);

	// Record button
	recordButton = new QPushButton(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.StartRecord")));
	recordButton->setMinimumHeight(40);
	recordButton->setStyleSheet(
		"QPushButton { background-color: #1e90ff; color: white; font-weight: bold; border-radius: 5px; }"
		"QPushButton:hover { background-color: #4169e1; }"
		"QPushButton:pressed { background-color: #0000cd; }"
	);
	connect(recordButton, &QPushButton::clicked, this, &AlphaPackerDock::onRecordButtonClicked);
	mainLayout->addWidget(recordButton);

	mainLayout->addStretch();

	// Author and version info
	QLabel *infoLabel = new QLabel(QString::fromUtf8("v" PLUGIN_VERSION " | Author: 葵花fa"));
	infoLabel->setAlignment(Qt::AlignCenter);
	infoLabel->setStyleSheet("color: #888888; font-size: 11px;");
	mainLayout->addWidget(infoLabel);

	// Initialize visibility based on rate control
	updateRateControlVisibility();
}

void AlphaPackerDock::refreshSourceList()
{
	QString currentSource = sourceCombo->currentData().toString();

	// Block signals during rebuild to avoid spurious saveSettings calls (#16)
	sourceCombo->blockSignals(true);

	sourceCombo->clear();
	sourceCombo->addItem(QString::fromUtf8(obs_module_text("AlphaPacker.Source.None")), "");
	obs_enum_sources(enum_sources_proc, sourceCombo);
	obs_enum_scenes(enum_sources_proc, sourceCombo); // Also enumerate scenes (#12)

	// Restore previous selection if still available
	if (!currentSource.isEmpty()) {
		int idx = sourceCombo->findData(currentSource);
		if (idx >= 0)
			sourceCombo->setCurrentIndex(idx);
	}

	sourceCombo->blockSignals(false);
}

void AlphaPackerDock::notifySourceChanged()
{
	// Emit signal to trigger refresh on main thread
	emit sourceListNeedsRefresh();
}

void AlphaPackerDock::onSourceListNeedsRefresh()
{
	// This runs on the main thread, safe to update UI
	refreshSourceList();
}

void AlphaPackerDock::onSourceChanged(int index)
{
	Q_UNUSED(index);
	// Save settings when source selection changes
	saveSettings();
}

void AlphaPackerDock::onBrowseClicked()
{
	// Use last saved path as starting directory
	QString startDir = outputPathEdit->text();
	if (startDir.isEmpty()) {
		// Default to user's home directory if no previous path
		startDir = QDir::homePath();
	}

	QString dir = QFileDialog::getExistingDirectory(
		this,
		QString::fromUtf8(obs_module_text("AlphaPacker.Dock.OutputPath")),
		startDir,
		QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
	);

	if (!dir.isEmpty()) {
		outputPathEdit->setText(dir);
		// Save settings immediately so the path is remembered
		saveSettings();
	}
}

void AlphaPackerDock::onRateControlChanged(int index)
{
	Q_UNUSED(index);
	updateRateControlVisibility();
}

void AlphaPackerDock::updateRateControlVisibility()
{
	int rateControl = rateControlCombo->currentData().toInt();

	// Show/hide bitrate or CQP based on rate control
	bool showBitrate = (rateControl == 0 || rateControl == 1); // CBR or VBR
	bool showCQP = (rateControl == 2); // CQP

	bitrateLabel->setVisible(showBitrate);
	bitrateSpinBox->setVisible(showBitrate);
	cqpLabel->setVisible(showCQP);
	cqpSpinBox->setVisible(showCQP);
}

void AlphaPackerDock::onRecordButtonClicked()
{
	if (isRecording) {
		// Already stopping, ignore
		if (isStopping)
			return;

		// Start async stop
		isStopping = true;
		stopCheckCount = 0;

		// Disable button and show stopping state
		recordButton->setEnabled(false);
		recordButton->setText(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Stopping")));
		statusLabel->setText(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Stopping")));

		// Stop updating time
		updateTimer->stop();

		// Begin async stop - this signals output to stop
		alpha_packer_begin_stop_recording();

		// Start polling for completion (every 50ms, max 5 seconds)
		stopCheckTimer->start(50);
	} else {
		// Start recording
		QString sourceName = sourceCombo->currentData().toString();
		QString outputPath = outputPathEdit->text();
		QString encoderId = encoderCombo->currentData().toString();
		int rateControl = rateControlCombo->currentData().toInt();
		int bitrate = bitrateSpinBox->value();
		int cqp = cqpSpinBox->value();

		// Validate source selection
		if (sourceName.isEmpty()) {
			QMessageBox::warning(this,
				QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Error")),
				QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Error.NoSource")));
			return;
		}

		// Validate output path
		if (outputPath.isEmpty()) {
			QMessageBox::warning(this,
				QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Error")),
				QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Error.NoOutputPath")));
			return;
		}

		// Validate output directory exists
		QDir outputDir(outputPath);
		if (!outputDir.exists()) {
			QMessageBox::warning(this,
				QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Error")),
				QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Error.InvalidOutputPath")));
			return;
		}

		// Check encoder dimension limits before starting
		obs_source_t *checkSource = obs_get_source_by_name(sourceName.toUtf8().constData());
		if (checkSource) {
			uint32_t srcW = obs_source_get_base_width(checkSource);
			uint32_t srcH = obs_source_get_base_height(checkSource);
			uint32_t packedH = srcH * 2;

			// Apply same scale logic as recording
			int scaleMode = outputScaleCombo->currentData().toInt();
			uint32_t outW = srcW, outH = packedH;
			if (scaleMode == 3) {
				uint64_t px = (uint64_t)outW * outH;
				if (px > 8000000) scaleMode = 2;
				else if (px > 4000000) scaleMode = 1;
				else scaleMode = 0;
			}
			if (scaleMode == 1) { outW = outW * 3 / 4; outH = outH * 3 / 4; }
			else if (scaleMode == 2) { outW /= 2; outH /= 2; }

			const char *fallback = alpha_packer_get_fallback_encoder(
				encoderId.toUtf8().constData(), outW, outH);
			if (fallback) {
				QString msg = QString(obs_module_text("AlphaPacker.Dock.Error.EncoderLimit"))
					.arg(outW).arg(outH)
					.arg(QString::fromUtf8(obs_encoder_get_display_name(
						encoderId.toUtf8().constData())))
					.arg(QString::fromUtf8(obs_encoder_get_display_name(fallback)));
				QMessageBox::StandardButton reply = QMessageBox::question(this,
					QString::fromUtf8(obs_module_text("AlphaPacker.Dock.EncoderFallback")),
					msg, QMessageBox::Yes | QMessageBox::No);
				if (reply == QMessageBox::Yes) {
					encoderId = QString::fromUtf8(fallback);
				} else {
					obs_source_release(checkSource);
					return;
				}
			}
			obs_source_release(checkSource);
		}

		alpha_packer_start_recording(
			sourceName.toUtf8().constData(),
			outputPath.toUtf8().constData(),
			encoderId.toUtf8().constData(),
			rateControl,
			bitrate,
			cqp,
			outputScaleCombo->currentData().toInt(),
			fpsModeCombo->currentData().toInt()
		);

		// Check if recording started successfully
		if (alpha_packer_is_recording()) {
			setRecordingState(true);
		} else {
			QMessageBox::warning(this,
				QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Error")),
				QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Error.RecordFailed")));
		}
	}
}

void AlphaPackerDock::setRecordingState(bool recording)
{
	isRecording = recording;

	if (recording) {
		recordButton->setText(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.StopRecord")));
		recordButton->setStyleSheet(
			"QPushButton { background-color: #dc3545; color: white; font-weight: bold; border-radius: 5px; }"
			"QPushButton:hover { background-color: #c82333; }"
			"QPushButton:pressed { background-color: #bd2130; }"
		);
		statusLabel->setText(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Recording")));
		recordingIndicator->setStyleSheet("background-color: #dc3545; border-radius: 8px;");
		healthIndicator->setStyleSheet("background-color: #28a745; border-radius: 8px;"); // green
		updateTimer->start(100); // Update every 100ms

		// Reset stats
		lastBytes = 0;
		lastBytesTime = 0;
		statsOutputFrames->setText("-");
		statsDroppedFrames->setText("-");
		statsSkippedFrames->setText("-");
		statsFileSize->setText("-");
		statsBitrate->setText("-");

		// Disable settings while recording
		sourceCombo->setEnabled(false);
		outputPathEdit->setEnabled(false);
		browseButton->setEnabled(false);
		encoderCombo->setEnabled(false);
		rateControlCombo->setEnabled(false);
		bitrateSpinBox->setEnabled(false);
		cqpSpinBox->setEnabled(false);
		outputScaleCombo->setEnabled(false);
		fpsModeCombo->setEnabled(false);
	} else {
		recordButton->setText(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.StartRecord")));
		recordButton->setStyleSheet(
			"QPushButton { background-color: #1e90ff; color: white; font-weight: bold; border-radius: 5px; }"
			"QPushButton:hover { background-color: #4169e1; }"
			"QPushButton:pressed { background-color: #0000cd; }"
		);
		statusLabel->setText(QString::fromUtf8(obs_module_text("AlphaPacker.Dock.Stopped")));
		recordingIndicator->setStyleSheet("background-color: gray; border-radius: 8px;");
		healthIndicator->setStyleSheet("background-color: gray; border-radius: 8px;"); // gray
		updateTimer->stop();
		timeLabel->setText("00:00:00");

		// Enable settings
		sourceCombo->setEnabled(true);
		outputPathEdit->setEnabled(true);
		browseButton->setEnabled(true);
		encoderCombo->setEnabled(true);
		rateControlCombo->setEnabled(true);
		bitrateSpinBox->setEnabled(true);
		cqpSpinBox->setEnabled(true);
		outputScaleCombo->setEnabled(true);
		fpsModeCombo->setEnabled(true);
	}
}

void AlphaPackerDock::updateRecordTime()
{
	if (!isRecording)
		return;

	uint64_t ns = alpha_packer_get_record_time();
	uint64_t seconds = ns / 1000000000ULL;
	uint64_t minutes = seconds / 60;
	uint64_t hours = minutes / 60;

	seconds %= 60;
	minutes %= 60;

	timeLabel->setText(QString("%1:%2:%3")
		.arg(hours, 2, 10, QChar('0'))
		.arg(minutes, 2, 10, QChar('0'))
		.arg(seconds, 2, 10, QChar('0')));

	// Update stats every ~1 second to avoid flickering
	uint64_t elapsed = ns;
	bool shouldUpdateStats = (elapsed - lastBytesTime >= 1000000000ULL) || lastBytesTime == 0;

	if (shouldUpdateStats) {
		int dropped = alpha_packer_get_frames_dropped();
		int outputTotal = alpha_packer_get_output_total_frames();
		uint64_t totalBytes = alpha_packer_get_total_bytes();
		uint32_t skipped = alpha_packer_get_skipped_frames();
		uint32_t videoTotal = alpha_packer_get_video_total_frames();

		// Output frames: outputTotal / videoTotal (percentage)
		if (videoTotal > 0) {
			double pct = (double)outputTotal / (double)videoTotal * 100.0;
			statsOutputFrames->setText(QString("%1 / %2 (%3%)")
				.arg(outputTotal)
				.arg(videoTotal)
				.arg(pct, 0, 'f', 1));
		} else {
			statsOutputFrames->setText("0 / 0");
		}

		// Dropped frames
		statsDroppedFrames->setText(QString::number(dropped));

		// Skipped frames
		statsSkippedFrames->setText(QString::number(skipped));

		// File size
		if (totalBytes >= 1073741824ULL) {
			statsFileSize->setText(QString("%1 GB")
				.arg((double)totalBytes / 1073741824.0, 0, 'f', 2));
		} else if (totalBytes >= 1048576ULL) {
			statsFileSize->setText(QString("%1 MB")
				.arg((double)totalBytes / 1048576.0, 0, 'f', 1));
		} else if (totalBytes >= 1024ULL) {
			statsFileSize->setText(QString("%1 KB")
				.arg((double)totalBytes / 1024.0, 0, 'f', 1));
		} else {
			statsFileSize->setText(QString("%1 B").arg(totalBytes));
		}

		// Actual bitrate (calculated over ~1s window)
		if (lastBytesTime > 0 && elapsed > lastBytesTime) {
			double deltaSec = (double)(elapsed - lastBytesTime) / 1000000000.0;
			if (deltaSec > 0.0) {
				double bitsPerSec = (double)(totalBytes - lastBytes) * 8.0 / deltaSec;
				double kbps = bitsPerSec / 1000.0;
				if (kbps >= 1000.0)
					statsBitrate->setText(QString("~%1 Mbps").arg(kbps / 1000.0, 0, 'f', 1));
				else
					statsBitrate->setText(QString("~%1 Kbps").arg((int)kbps));
			}
		}
		lastBytes = totalBytes;
		lastBytesTime = elapsed;

		// Health indicator color
		if (videoTotal > 0) {
			double dropRate = (double)dropped / (double)videoTotal;
			if (dropped == 0 && skipped == 0) {
				healthIndicator->setStyleSheet("background-color: #28a745; border-radius: 8px;");
			} else if (dropRate < 0.01 && skipped < 10) {
				healthIndicator->setStyleSheet("background-color: #ffc107; border-radius: 8px;");
			} else {
				healthIndicator->setStyleSheet("background-color: #dc3545; border-radius: 8px;");
			}
		}
	}

	// Check if still recording (in case stopped externally)
	if (!alpha_packer_is_recording()) {
		setRecordingState(false);
	}
}

void AlphaPackerDock::loadSettings()
{
	// Load settings from OBS user config
	config_t *config = obs_frontend_get_user_config();
	if (!config)
		return;

	const char *sourceName = config_get_string(config, "AlphaPacker", "SourceName");
	const char *outputPath = config_get_string(config, "AlphaPacker", "OutputPath");
	const char *encoderId = config_get_string(config, "AlphaPacker", "Encoder");
	int rateControl = (int)config_get_int(config, "AlphaPacker", "RateControl");
	int bitrate = (int)config_get_int(config, "AlphaPacker", "Bitrate");
	int cqp = (int)config_get_int(config, "AlphaPacker", "CQP");
	int outputScale = (int)config_get_int(config, "AlphaPacker", "OutputScale");
	int fpsMode = (int)config_get_int(config, "AlphaPacker", "FpsMode");

	// Restore last selected source
	if (sourceName && *sourceName) {
		int idx = sourceCombo->findData(QString::fromUtf8(sourceName));
		if (idx >= 0)
			sourceCombo->setCurrentIndex(idx);
	}

	if (outputPath && *outputPath)
		outputPathEdit->setText(QString::fromUtf8(outputPath));

	if (encoderId && *encoderId) {
		int idx = encoderCombo->findData(QString::fromUtf8(encoderId));
		if (idx >= 0)
			encoderCombo->setCurrentIndex(idx);
	}

	if (rateControl >= 0 && rateControl <= 2)
		rateControlCombo->setCurrentIndex(rateControl);

	if (bitrate >= 1000)
		bitrateSpinBox->setValue(bitrate);

	if (cqp >= 0 && cqp <= 51)
		cqpSpinBox->setValue(cqp);

	// Load output scale (default to Auto=3)
	if (outputScale >= 0 && outputScale <= 3) {
		int idx = outputScaleCombo->findData(outputScale);
		if (idx >= 0)
			outputScaleCombo->setCurrentIndex(idx);
	} else {
		outputScaleCombo->setCurrentIndex(3); // Auto
	}

	// Load fps mode (default to Auto=0)
	if (fpsMode >= 0 && fpsMode <= 2) {
		int idx = fpsModeCombo->findData(fpsMode);
		if (idx >= 0)
			fpsModeCombo->setCurrentIndex(idx);
	}

	updateRateControlVisibility();
}

void AlphaPackerDock::saveSettings()
{
	// Save settings to OBS user config
	config_t *config = obs_frontend_get_user_config();
	if (!config)
		return;

	config_set_string(config, "AlphaPacker", "SourceName",
		sourceCombo->currentData().toString().toUtf8().constData());
	config_set_string(config, "AlphaPacker", "OutputPath",
		outputPathEdit->text().toUtf8().constData());
	config_set_string(config, "AlphaPacker", "Encoder",
		encoderCombo->currentData().toString().toUtf8().constData());
	config_set_int(config, "AlphaPacker", "RateControl",
		rateControlCombo->currentData().toInt());
	config_set_int(config, "AlphaPacker", "Bitrate",
		bitrateSpinBox->value());
	config_set_int(config, "AlphaPacker", "CQP",
		cqpSpinBox->value());
	config_set_int(config, "AlphaPacker", "OutputScale",
		outputScaleCombo->currentData().toInt());
	config_set_int(config, "AlphaPacker", "FpsMode",
		fpsModeCombo->currentData().toInt());

	config_save(config);
}

void AlphaPackerDock::checkStopComplete()
{
	stopCheckCount++;

	// Check if output has stopped
	if (!alpha_packer_is_output_active()) {
		// Output stopped, finish cleanup
		stopCheckTimer->stop();
		alpha_packer_finish_stop_recording();

		// Update UI
		isStopping = false;
		setRecordingState(false);
		recordButton->setEnabled(true);
		return;
	}

	// Timeout after 5 seconds (100 * 50ms) (#11)
	if (stopCheckCount >= 100) {
		stopCheckTimer->stop();

		// Force stop output first, then finish cleanup
		alpha_packer_force_stop_output();
		alpha_packer_finish_stop_recording();

		// Update UI
		isStopping = false;
		setRecordingState(false);
		recordButton->setEnabled(true);
	}
}

// C interface implementation
extern "C" void alpha_packer_create_dock(void)
{
	// Create dock content widget
	AlphaPackerDock *dockContent = new AlphaPackerDock();

	// Use obs_frontend_add_dock_by_id to register dock with OBS
	// This function creates the QDockWidget wrapper and adds it to View menu
	const char *dockId = "alpha-packer-dock";
	const char *dockTitle = obs_module_text("AlphaPacker.Dock.Title");

	obs_frontend_add_dock_by_id(dockId, dockTitle, dockContent);
}
