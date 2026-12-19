#pragma once

#include "musicdl/downloader.hpp"
#include "musicdl/types.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <memory>
#include <unordered_map>

namespace musicdl {

struct QueueRowWidgets {
    QFrame* container = nullptr;
    QLabel* title_label = nullptr;
    QLabel* meta_label = nullptr;
    QProgressBar* progress_bar = nullptr;
    QPushButton* cancel_btn = nullptr;
    QPushButton* retry_btn = nullptr;
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void SwitchPage(int index);
    void HandlePasteClipboard();
    void HandleStartDownload();
    void HandleRefreshNetwork();
    void HandleBrowseOutputDir();
    void HandleSaveSettings();
    void HandleUpdateYtDlp();
    void HandleClearHistory();
    void HandleThemeChanged(const QString& theme);

private:
    void SetupUi();
    QWidget* BuildDownloadsPage();
    QWidget* BuildNetworkPage();
    QWidget* BuildHistoryPage();
    QWidget* BuildSettingsPage();

    void ApplyTheme(const QString& theme_name);
    void UpdateTaskRow(const DownloadTask& task);
    void UpdateNetworkDisplay(const NetworkInfo& info);
    void RefreshHistoryTable();
    void RefreshDependencies();

    AppSettings settings_;
    std::unique_ptr<Downloader> downloader_;

    QStackedWidget* pages_ = nullptr;
    QPushButton* nav_downloads_ = nullptr;
    QPushButton* nav_network_ = nullptr;
    QPushButton* nav_history_ = nullptr;
    QPushButton* nav_settings_ = nullptr;
    QLabel* sidebar_warp_badge_ = nullptr;

    /* Downloads page */
    QPlainTextEdit* url_input_ = nullptr;
    QCheckBox* playlist_checkbox_ = nullptr;
    QVBoxLayout* queue_layout_ = nullptr;
    QLabel* queue_empty_label_ = nullptr;
    std::unordered_map<uint64_t, QueueRowWidgets> queue_rows_;

    /* Network page */
    QLabel* net_warp_value_ = nullptr;
    QLabel* net_ipv4_value_ = nullptr;
    QLabel* net_ipv6_value_ = nullptr;
    QLabel* net_country_value_ = nullptr;
    QLabel* net_isp_value_ = nullptr;
    QLabel* net_note_label_ = nullptr;
    QPushButton* net_refresh_btn_ = nullptr;
    QTimer* net_timer_ = nullptr;

    /* History page */
    QTableWidget* history_table_ = nullptr;

    /* Settings page */
    QLineEdit* output_dir_edit_ = nullptr;
    QLineEdit* filename_template_edit_ = nullptr;
    QCheckBox* strip_quality_check_ = nullptr;
    QLineEdit* custom_artist_edit_ = nullptr;
    QLineEdit* custom_album_edit_ = nullptr;
    QLineEdit* custom_genre_edit_ = nullptr;
    QLineEdit* custom_year_edit_ = nullptr;
    QComboBox* bitrate_combo_ = nullptr;
    QCheckBox* dup_check_ = nullptr;
    QCheckBox* meta_check_ = nullptr;
    QCheckBox* thumb_check_ = nullptr;
    QSpinBox* retries_spin_ = nullptr;
    QSpinBox* refresh_spin_ = nullptr;
    QCheckBox* auto_start_check_ = nullptr;
    QCheckBox* bg_service_check_ = nullptr;
    QCheckBox* sys_auth_check_ = nullptr;
    QComboBox* theme_combo_ = nullptr;
    QLabel* dep_ytdlp_label_ = nullptr;
    QLabel* dep_ffmpeg_label_ = nullptr;
    QLabel* dep_warp_label_ = nullptr;
    QPushButton* update_ytdlp_btn_ = nullptr;
};

} /* namespace musicdl */
