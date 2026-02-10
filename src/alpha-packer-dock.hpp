/*
 * OBS Alpha Packer - Dock Control Panel
 * Author: 葵花fa
 *
 * This file defines the Qt-based Dock widget that provides
 * a standalone control panel for Alpha Packer recording.
 */

#pragma once

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QTimer>
#include <QGroupBox>
#include <atomic>

class AlphaPackerDock : public QWidget {
	Q_OBJECT

public:
	explicit AlphaPackerDock(QWidget *parent = nullptr);
	~AlphaPackerDock();

	// Source change notification (called from signal handler)
	void notifySourceChanged();

signals:
	void sourceListNeedsRefresh();

private slots:
	void onRecordButtonClicked();
	void onSourceChanged(int index);
	void onBrowseClicked();
	void onRateControlChanged(int index);
	void updateRecordTime();
	void refreshSourceList();
	void checkStopComplete();
	void onSourceListNeedsRefresh();

private:
	void setupUI();
	void setRecordingState(bool recording);
	void updateRateControlVisibility();
	void loadSettings();
	void saveSettings();

	// UI elements
	QComboBox *sourceCombo = nullptr;       // Source selection
	QPushButton *recordButton = nullptr;    // Record button
	QLabel *statusLabel = nullptr;          // Status label (Recording/Stopped)
	QLabel *timeLabel = nullptr;            // Duration display (00:00:00)
	QLabel *recordingIndicator = nullptr;   // Red dot indicator

	// Settings section
	QLineEdit *outputPathEdit = nullptr;    // Output path
	QPushButton *browseButton = nullptr;    // Browse button
	QComboBox *encoderCombo = nullptr;      // Encoder selection
	QComboBox *rateControlCombo = nullptr;  // Rate control
	QComboBox *outputScaleCombo = nullptr;  // Output scale
	QComboBox *fpsModeCombo = nullptr;      // FPS mode
	QSpinBox *bitrateSpinBox = nullptr;     // Bitrate
	QSpinBox *cqpSpinBox = nullptr;         // CQP value
	QLabel *bitrateLabel = nullptr;         // Bitrate label
	QLabel *cqpLabel = nullptr;             // CQP label

	// Stats section (方案 B+C)
	QLabel *healthIndicator = nullptr;        // Health indicator light (green/yellow/red)
	QGroupBox *statsGroup = nullptr;          // Collapsible stats panel
	QLabel *statsOutputFrames = nullptr;      // Output frames: x / y (xx.x%)
	QLabel *statsDroppedFrames = nullptr;     // Encoder dropped frames
	QLabel *statsSkippedFrames = nullptr;     // Render skipped frames
	QLabel *statsFileSize = nullptr;          // Output file size
	QLabel *statsBitrate = nullptr;           // Actual bitrate

	// Timers
	QTimer *updateTimer = nullptr;
	QTimer *stopCheckTimer = nullptr;

	// State
	bool isRecording = false;
	bool isStopping = false;
	int stopCheckCount = 0;

public:
	std::atomic<bool> m_destroyed{false};

private:

	// Stats state
	uint64_t lastBytes = 0;
	uint64_t lastBytesTime = 0;
};

// C interface for creating dock from C code
extern "C" {
	void alpha_packer_create_dock(void);
}
