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
	bool isDestroying() const { return m_destroying.load(); }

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
	QComboBox *sourceCombo;       // Source selection
	QPushButton *recordButton;    // Record button
	QLabel *statusLabel;          // Status label (Recording/Stopped)
	QLabel *timeLabel;            // Duration display (00:00:00)
	QLabel *recordingIndicator;   // Red dot indicator

	// Settings section
	QLineEdit *outputPathEdit;    // Output path
	QPushButton *browseButton;    // Browse button
	QComboBox *encoderCombo;      // Encoder selection
	QComboBox *rateControlCombo;  // Rate control
	QComboBox *outputScaleCombo;  // Output scale
	QComboBox *fpsModeCombo;      // FPS mode
	QSpinBox *bitrateSpinBox;     // Bitrate
	QSpinBox *cqpSpinBox;         // CQP value
	QLabel *bitrateLabel;         // Bitrate label
	QLabel *cqpLabel;             // CQP label

	// Stats section (方案 B+C)
	QLabel *healthIndicator;        // Health indicator light (green/yellow/red)
	QGroupBox *statsGroup;          // Collapsible stats panel
	QLabel *statsOutputFrames;      // Output frames: x / y (xx.x%)
	QLabel *statsDroppedFrames;     // Encoder dropped frames
	QLabel *statsSkippedFrames;     // Render skipped frames
	QLabel *statsFileSize;          // Output file size
	QLabel *statsBitrate;           // Actual bitrate

	// Timers
	QTimer *updateTimer;
	QTimer *stopCheckTimer;

	// State
	std::atomic<bool> m_destroying{false};
	bool isRecording;
	bool isStopping;
	int stopCheckCount;

	// Stats state
	uint64_t lastBytes;
	uint64_t lastBytesTime;
};

// C interface for creating dock from C code
extern "C" {
	void alpha_packer_create_dock(void);
}
