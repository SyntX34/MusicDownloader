#pragma once

#include "musicdl/downloader.hpp"
#include "musicdl/types.hpp"
#include "metricgraph.hpp"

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
    QLabel* thumb_label = nullptr;
    QLabel* title_label = nullptr;
    QLabel* meta_label = nullptr;
    QProgressBar* progress_bar = nullptr;
    QPushButton* cancel_btn = nullptr;
    QPushButton* retry_btn = nullptr;
    DownloadStatus status = DownloadStatus::Queued;
    QString title_text;
    QString url_text;
    bool thumb_requested = false;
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
    void HandleRefreshProcessViewer();
    void HandleFreeUnusedMemory();
    void HandleMediaModeChanged();
    void HandleRunBenchmark();

private:
    void SetupUi();
    QWidget* BuildDownloadsPage();
    QWidget* BuildNetworkPage();
    QWidget* BuildHistoryPage();
    QWidget* BuildSettingsPage();
    QWidget* BuildProcessPage();

    void ApplyTheme(const QString& theme_name);
    void UpdateTaskRow(const DownloadTask& task);
    void ApplyQueueFilter();
    void LoadThumbnailAsync(uint64_t task_id, const std::string& thumb_url);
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
    QPushButton* nav_process_ = nullptr;
    QLabel* sidebar_warp_badge_ = nullptr;

    /* Downloads page */
    QPlainTextEdit* url_input_ = nullptr;
    QComboBox* dl_mode_combo_ = nullptr;
    QComboBox* dl_format_combo_ = nullptr;
    QComboBox* dl_quality_combo_ = nullptr;
    QCheckBox* dl_subs_check_ = nullptr;
    QComboBox* dl_sub_lang_combo_ = nullptr;
    QPushButton* dl_start_btn_ = nullptr;
    QCheckBox* playlist_checkbox_ = nullptr;
    QLabel* queue_count_label_ = nullptr;
    QPushButton* filter_all_btn_ = nullptr;
    QPushButton* filter_queued_btn_ = nullptr;
    QPushButton* filter_finished_btn_ = nullptr;
    QPushButton* filter_failed_btn_ = nullptr;
    QLineEdit* queue_search_edit_ = nullptr;
    int active_queue_filter_ = 0; /* 0=All, 1=Queued/Active, 2=Finished, 3=Failed/Cancelled */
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
    QSpinBox* concurrent_spin_ = nullptr;
    QPushButton* benchmark_btn_ = nullptr;
    QLabel* benchmark_result_label_ = nullptr;
    QSpinBox* refresh_spin_ = nullptr;
    QCheckBox* auto_start_check_ = nullptr;
    QCheckBox* bg_service_check_ = nullptr;
    QCheckBox* sys_auth_check_ = nullptr;
    QComboBox* theme_combo_ = nullptr;
    QLabel* dep_ytdlp_label_ = nullptr;
    QLabel* dep_ffmpeg_label_ = nullptr;
    QLabel* dep_warp_label_ = nullptr;
    QPushButton* update_ytdlp_btn_ = nullptr;

    /* Process Viewer page */
    QLabel* proc_mem_card_ = nullptr;
    QLabel* proc_ram_card_ = nullptr;
    QLabel* proc_cpu_card_ = nullptr;
    QLabel* proc_threads_card_ = nullptr;
    MetricGraphWidget* proc_mem_graph_ = nullptr;
    MetricGraphWidget* proc_cpu_graph_ = nullptr;
    QTableWidget* proc_table_ = nullptr;
    QLabel* proc_commit_val_ = nullptr;
    QLabel* proc_peak_val_ = nullptr;
    QLabel* proc_cputime_val_ = nullptr;
    QLabel* proc_handles_val_ = nullptr;
    QLabel* proc_uptime_val_ = nullptr;
    QLabel* proc_free_status_ = nullptr;
    QTimer* proc_timer_ = nullptr;
    QTimer* idle_trim_timer_ = nullptr;
};

} /* namespace musicdl */
