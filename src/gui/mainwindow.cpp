#include "mainwindow.hpp"
#include "theme.hpp"

#include "musicdl/benchmark.hpp"
#include "musicdl/dependencies.hpp"
#include "musicdl/history.hpp"
#include "musicdl/network.hpp"
#include "musicdl/process_monitor.hpp"
#include "musicdl/settings.hpp"
#include "musicdl/system.hpp"
#include "musicdl/warp.hpp"

#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QMessageBox>
#include <QMetaObject>
#include <QPixmap>
#include <QScrollArea>
#include <QUrl>

#include <thread>

namespace musicdl {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      settings_(SettingsManager::Load()),
      downloader_(std::make_unique<Downloader>(settings_)) {

    setWindowTitle(QString("MusicDownloader v%1").arg(MUSICDL_VERSION));
    setWindowIcon(QIcon(":/icons/app_icon.svg"));
    resize(1080, 720);
    setMinimumSize(860, 580);

    SetupUi();
    ApplyTheme(QString::fromStdString(settings_.theme));

    downloader_->SetTaskCallback([this](const DownloadTask& task) {
        QMetaObject::invokeMethod(this, [this, task]() {
            UpdateTaskRow(task);
            if (task.status == DownloadStatus::Completed ||
                task.status == DownloadStatus::Failed ||
                task.status == DownloadStatus::Skipped) {
                RefreshHistoryTable();
            }
        }, Qt::QueuedConnection);
    });

    net_timer_ = new QTimer(this);
    connect(net_timer_, &QTimer::timeout, this, &MainWindow::HandleRefreshNetwork);
    if (settings_.network_refresh_seconds > 0) {
        net_timer_->start(settings_.network_refresh_seconds * 1000);
    }

    proc_timer_ = new QTimer(this);
    connect(proc_timer_, &QTimer::timeout, this, &MainWindow::HandleRefreshProcessViewer);

    /* Automatically trim unused working-set memory every 5 minutes when idle. */
    idle_trim_timer_ = new QTimer(this);
    connect(idle_trim_timer_, &QTimer::timeout, this, [this]() {
        if (!downloader_->HasActiveTasks()) {
            ProcessMonitor::FreeUnusedMemory();
        }
    });
    idle_trim_timer_->start(5 * 60 * 1000);

    RefreshHistoryTable();
    RefreshDependencies();
    HandleRefreshNetwork();
}

MainWindow::~MainWindow() = default;

void MainWindow::SetupUi() {
    auto* central = new QWidget(this);
    central->setObjectName("centralWidget");
    setCentralWidget(central);

    auto* root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    /* Sidebar */
    auto* sidebar = new QFrame(central);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(220);
    auto* side_layout = new QVBoxLayout(sidebar);
    side_layout->setContentsMargins(16, 20, 16, 20);
    side_layout->setSpacing(8);

    auto* title = new QLabel("MusicDownloader", sidebar);
    title->setObjectName("appTitle");
    side_layout->addWidget(title);

    auto* subtitle = new QLabel(QString("v%1  |  by SyntX34").arg(MUSICDL_VERSION), sidebar);
    subtitle->setObjectName("mutedLabel");
    side_layout->addWidget(subtitle);
    side_layout->addSpacing(16);

    auto make_nav = [&](const QString& text, int idx) {
        auto* btn = new QPushButton(text, sidebar);
        btn->setObjectName("navButton");
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, idx]() { SwitchPage(idx); });
        side_layout->addWidget(btn);
        return btn;
    };

    nav_downloads_ = make_nav("Downloads", 0);
    nav_network_ = make_nav("Network && WARP", 1);
    nav_history_ = make_nav("History", 2);
    nav_settings_ = make_nav("Settings", 3);
    nav_process_ = make_nav("Process Viewer", 4);

    side_layout->addStretch();

    sidebar_warp_badge_ = new QLabel("WARP: Checking...", sidebar);
    sidebar_warp_badge_->setWordWrap(true);
    sidebar_warp_badge_->setStyleSheet("padding: 8px 10px; border-radius: 8px; background-color: #1e293b; color: #94a3b8; font-weight: 600;");
    side_layout->addWidget(sidebar_warp_badge_);

    root->addWidget(sidebar);

    /* Stacked main pages */
    pages_ = new QStackedWidget(central);
    pages_->addWidget(BuildDownloadsPage());
    pages_->addWidget(BuildNetworkPage());
    pages_->addWidget(BuildHistoryPage());
    pages_->addWidget(BuildSettingsPage());
    pages_->addWidget(BuildProcessPage());
    root->addWidget(pages_, 1);

    SwitchPage(0);
}

QWidget* MainWindow::BuildDownloadsPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    auto* header = new QLabel("Download Audio & Video");
    header->setObjectName("pageHeader");
    layout->addWidget(header);

    auto* sub = new QLabel("Supports YouTube, Spotify, Facebook, Instagram, SoundCloud, TikTok, and more. Download only authorized content.");
    sub->setObjectName("mutedLabel");
    sub->setWordWrap(true);
    layout->addWidget(sub);

    /* Input card */
    auto* input_card = new QFrame();
    input_card->setObjectName("card");
    auto* card_layout = new QVBoxLayout(input_card);
    card_layout->setContentsMargins(16, 16, 16, 16);
    card_layout->setSpacing(10);

    url_input_ = new QPlainTextEdit();
    url_input_->setPlaceholderText("Paste one or more URLs (one per line)...");
    url_input_->setFixedHeight(88);
    card_layout->addWidget(url_input_);

    /* Media Mode / Format / Quality selector row */
    auto* media_row = new QHBoxLayout();
    media_row->setSpacing(10);
    dl_mode_combo_ = new QComboBox();
    dl_mode_combo_->addItems({"Audio", "Video"});
    dl_mode_combo_->setCurrentText(settings_.media_type == "video" ? "Video" : "Audio");

    dl_format_combo_ = new QComboBox();
    dl_quality_combo_ = new QComboBox();

    media_row->addWidget(new QLabel("Mode:"));
    media_row->addWidget(dl_mode_combo_);
    media_row->addWidget(new QLabel("Format:"));
    media_row->addWidget(dl_format_combo_);
    media_row->addWidget(new QLabel("Quality:"));
    media_row->addWidget(dl_quality_combo_);

    dl_subs_check_ = new QCheckBox("Subtitles");
    dl_subs_check_->setChecked(settings_.download_subtitles);
    dl_sub_lang_combo_ = new QComboBox();
    dl_sub_lang_combo_->setEditable(true);
    dl_sub_lang_combo_->addItems({"en", "en,es", "ja", "ko", "fr", "de", "hi", "ne", "all"});
    dl_sub_lang_combo_->setCurrentText(QString::fromStdString(settings_.subtitle_lang));
    dl_sub_lang_combo_->setEnabled(settings_.download_subtitles);
    dl_sub_lang_combo_->setFixedWidth(92);
    connect(dl_subs_check_, &QCheckBox::toggled, dl_sub_lang_combo_, &QComboBox::setEnabled);

    media_row->addSpacing(8);
    media_row->addWidget(dl_subs_check_);
    media_row->addWidget(dl_sub_lang_combo_);
    media_row->addStretch();
    card_layout->addLayout(media_row);

    auto* controls = new QHBoxLayout();
    playlist_checkbox_ = new QCheckBox("Download full playlist");
    controls->addWidget(playlist_checkbox_);
    controls->addStretch();

    auto* paste_btn = new QPushButton("Paste Clipboard");
    connect(paste_btn, &QPushButton::clicked, this, &MainWindow::HandlePasteClipboard);
    controls->addWidget(paste_btn);

    dl_start_btn_ = new QPushButton("Download");
    dl_start_btn_->setObjectName("primaryButton");
    connect(dl_start_btn_, &QPushButton::clicked, this, &MainWindow::HandleStartDownload);
    controls->addWidget(dl_start_btn_);

    connect(dl_mode_combo_, &QComboBox::currentTextChanged, this, &MainWindow::HandleMediaModeChanged);
    connect(dl_format_combo_, &QComboBox::currentTextChanged, this, [this]() {
        if (dl_start_btn_ && dl_format_combo_ && dl_quality_combo_) {
            dl_start_btn_->setText(QString("Download %1 (%2)")
                .arg(dl_format_combo_->currentText().toUpper(), dl_quality_combo_->currentText()));
        }
    });
    connect(dl_quality_combo_, &QComboBox::currentTextChanged, this, [this]() {
        if (dl_start_btn_ && dl_format_combo_ && dl_quality_combo_) {
            dl_start_btn_->setText(QString("Download %1 (%2)")
                .arg(dl_format_combo_->currentText().toUpper(), dl_quality_combo_->currentText()));
        }
    });
    HandleMediaModeChanged();

    card_layout->addLayout(controls);
    layout->addWidget(input_card);

    /* Queue header + filter navigator */
    auto* q_header_row = new QHBoxLayout();
    queue_count_label_ = new QLabel("Download Queue (0)");
    queue_count_label_->setStyleSheet("font-size: 15px; font-weight: 600;");
    q_header_row->addWidget(queue_count_label_);
    q_header_row->addStretch();

    auto* cancel_all_btn = new QPushButton("Cancel All");
    cancel_all_btn->setObjectName("dangerButton");
    connect(cancel_all_btn, &QPushButton::clicked, this, [this]() { downloader_->CancelAll(); });
    q_header_row->addWidget(cancel_all_btn);
    layout->addLayout(q_header_row);

    auto* filter_row = new QHBoxLayout();
    filter_row->setSpacing(8);
    auto make_filter_btn = [&](const QString& label, int mode) {
        auto* btn = new QPushButton(label);
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, mode]() {
            active_queue_filter_ = mode;
            ApplyQueueFilter();
        });
        filter_row->addWidget(btn);
        return btn;
    };
    filter_all_btn_ = make_filter_btn("All (0)", 0);
    filter_queued_btn_ = make_filter_btn("Queued (0)", 1);
    filter_finished_btn_ = make_filter_btn("Finished (0)", 2);
    filter_failed_btn_ = make_filter_btn("Failed (0)", 3);

    queue_search_edit_ = new QLineEdit();
    queue_search_edit_->setPlaceholderText("Filter queue by title or URL...");
    connect(queue_search_edit_, &QLineEdit::textChanged, this, [this]() { ApplyQueueFilter(); });
    filter_row->addWidget(queue_search_edit_, 1);
    layout->addLayout(filter_row);

    /* Scrollable queue */
    auto* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    auto* queue_container = new QWidget();
    queue_layout_ = new QVBoxLayout(queue_container);
    queue_layout_->setContentsMargins(0, 0, 0, 0);
    queue_layout_->setSpacing(10);

    queue_empty_label_ = new QLabel("No downloads in queue yet.");
    queue_empty_label_->setObjectName("mutedLabel");
    queue_empty_label_->setAlignment(Qt::AlignCenter);
    queue_layout_->addWidget(queue_empty_label_);
    queue_layout_->addStretch();

    scroll->setWidget(queue_container);
    layout->addWidget(scroll, 1);

    return page;
}

QWidget* MainWindow::BuildNetworkPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    auto* top_row = new QHBoxLayout();
    auto* header = new QLabel("Network & Cloudflare WARP");
    header->setObjectName("pageHeader");
    top_row->addWidget(header);
    top_row->addStretch();

    net_refresh_btn_ = new QPushButton("Refresh Now");
    net_refresh_btn_->setObjectName("primaryButton");
    connect(net_refresh_btn_, &QPushButton::clicked, this, &MainWindow::HandleRefreshNetwork);
    top_row->addWidget(net_refresh_btn_);
    layout->addLayout(top_row);

    auto* sub = new QLabel("Read-only network inspection via local warp-cli and Cloudflare trace. Network settings are never modified.");
    sub->setObjectName("mutedLabel");
    sub->setWordWrap(true);
    layout->addWidget(sub);

    auto* card = new QFrame();
    card->setObjectName("card");
    auto* form = new QFormLayout(card);
    form->setContentsMargins(20, 20, 20, 20);
    form->setSpacing(14);

    net_warp_value_ = new QLabel("Checking...");
    net_warp_value_->setStyleSheet("font-weight: 700; font-size: 14px;");
    net_ipv4_value_ = new QLabel("...");
    net_ipv6_value_ = new QLabel("...");
    net_country_value_ = new QLabel("...");
    net_isp_value_ = new QLabel("...");

    form->addRow("WARP Status:", net_warp_value_);
    form->addRow("Public IPv4:", net_ipv4_value_);
    form->addRow("Public IPv6:", net_ipv6_value_);
    form->addRow("Approximate Country:", net_country_value_);
    form->addRow("ISP:", net_isp_value_);

    layout->addWidget(card);

    net_note_label_ = new QLabel("");
    net_note_label_->setObjectName("mutedLabel");
    net_note_label_->setWordWrap(true);
    layout->addWidget(net_note_label_);
    layout->addStretch();

    return page;
}

QWidget* MainWindow::BuildHistoryPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    auto* top_row = new QHBoxLayout();
    auto* header = new QLabel("Download History");
    header->setObjectName("pageHeader");
    top_row->addWidget(header);
    top_row->addStretch();

    auto* open_dir_btn = new QPushButton("Open Music Folder");
    connect(open_dir_btn, &QPushButton::clicked, this, [this]() {
        SettingsManager::EnsureOutputDirectory(settings_.output_dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdString(settings_.output_dir)));
    });
    top_row->addWidget(open_dir_btn);

    auto* clear_btn = new QPushButton("Clear History");
    clear_btn->setObjectName("dangerButton");
    connect(clear_btn, &QPushButton::clicked, this, &MainWindow::HandleClearHistory);
    top_row->addWidget(clear_btn);
    layout->addLayout(top_row);

    history_table_ = new QTableWidget(0, 4);
    history_table_->setHorizontalHeaderLabels({"Timestamp", "Title", "Status", "URL"});
    history_table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    history_table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    history_table_->setAlternatingRowColors(true);
    history_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    history_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(history_table_, 1);

    return page;
}

QWidget* MainWindow::BuildSettingsPage() {
    auto* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    auto* header = new QLabel("Settings, Metadata & System");
    header->setObjectName("pageHeader");
    layout->addWidget(header);

    /* General & Filename/Metadata settings card */
    auto* settings_card = new QFrame();
    settings_card->setObjectName("card");
    auto* form = new QFormLayout(settings_card);
    form->setContentsMargins(20, 20, 20, 20);
    form->setSpacing(12);

    auto* dir_row = new QHBoxLayout();
    output_dir_edit_ = new QLineEdit(QString::fromStdString(settings_.output_dir));
    auto* browse_btn = new QPushButton("Browse...");
    connect(browse_btn, &QPushButton::clicked, this, &MainWindow::HandleBrowseOutputDir);
    dir_row->addWidget(output_dir_edit_, 1);
    dir_row->addWidget(browse_btn);
    form->addRow("Output Directory:", dir_row);

    filename_template_edit_ = new QLineEdit(QString::fromStdString(settings_.filename_template));
    filename_template_edit_->setPlaceholderText("%(title)s  or  %(artist)s - %(title)s");
    form->addRow("Filename Template:", filename_template_edit_);

    strip_quality_check_ = new QCheckBox("Strip junk quality/video tags (e.g. 320k, Official Video) from titles");
    strip_quality_check_->setChecked(settings_.strip_quality_tags);
    form->addRow("", strip_quality_check_);

    bitrate_combo_ = new QComboBox();
    bitrate_combo_->addItems({"320", "256", "192", "128"});
    bitrate_combo_->setCurrentText(QString::number(settings_.audio_bitrate_kbps));
    form->addRow("MP3 Bitrate (kbps):", bitrate_combo_);

    custom_artist_edit_ = new QLineEdit(QString::fromStdString(settings_.custom_artist));
    custom_artist_edit_->setPlaceholderText("Leave empty to keep original source artist");
    form->addRow("Override Artist Tag:", custom_artist_edit_);

    custom_album_edit_ = new QLineEdit(QString::fromStdString(settings_.custom_album));
    custom_album_edit_->setPlaceholderText("Leave empty to keep original source album");
    form->addRow("Override Album Tag:", custom_album_edit_);

    custom_genre_edit_ = new QLineEdit(QString::fromStdString(settings_.custom_genre));
    custom_genre_edit_->setPlaceholderText("Optional genre tag");
    form->addRow("Override Genre Tag:", custom_genre_edit_);

    custom_year_edit_ = new QLineEdit(QString::fromStdString(settings_.custom_year));
    custom_year_edit_->setPlaceholderText("Optional release year");
    form->addRow("Override Year Tag:", custom_year_edit_);

    theme_combo_ = new QComboBox();
    theme_combo_->addItems({"dark", "light"});
    theme_combo_->setCurrentText(QString::fromStdString(settings_.theme));
    connect(theme_combo_, &QComboBox::currentTextChanged, this, &MainWindow::HandleThemeChanged);
    form->addRow("Theme:", theme_combo_);

    dup_check_ = new QCheckBox("Prevent duplicate downloads");
    dup_check_->setChecked(settings_.prevent_duplicates);
    form->addRow("", dup_check_);

    meta_check_ = new QCheckBox("Embed artist, title, and album metadata");
    meta_check_->setChecked(settings_.embed_metadata);
    form->addRow("", meta_check_);

    thumb_check_ = new QCheckBox("Embed cover artwork when available");
    thumb_check_->setChecked(settings_.embed_thumbnail);
    form->addRow("", thumb_check_);

    retries_spin_ = new QSpinBox();
    retries_spin_->setRange(0, 5);
    retries_spin_->setValue(settings_.max_retries);
    retries_spin_->setMinimumHeight(36);
    retries_spin_->setMinimumWidth(120);
    form->addRow("Max Retries:", retries_spin_);

    auto* conc_row = new QHBoxLayout();
    concurrent_spin_ = new QSpinBox();
    concurrent_spin_->setRange(1, 10);
    concurrent_spin_->setValue(settings_.max_concurrent_downloads);
    concurrent_spin_->setMinimumHeight(36);
    concurrent_spin_->setMinimumWidth(120);
    benchmark_btn_ = new QPushButton("Benchmark && Auto-Set");
    benchmark_btn_->setMinimumHeight(36);
    connect(benchmark_btn_, &QPushButton::clicked, this, &MainWindow::HandleRunBenchmark);
    conc_row->addWidget(concurrent_spin_);
    conc_row->addWidget(benchmark_btn_);
    conc_row->addStretch();
    form->addRow("Concurrent Downloads:", conc_row);

    benchmark_result_label_ = new QLabel("Automatically tuned to your hardware; click Benchmark to measure network speed too.");
    benchmark_result_label_->setObjectName("mutedLabel");
    benchmark_result_label_->setWordWrap(true);
    form->addRow("", benchmark_result_label_);

    refresh_spin_ = new QSpinBox();
    refresh_spin_->setRange(0, 600);
    refresh_spin_->setSuffix(" sec (0 = manual)");
    refresh_spin_->setValue(settings_.network_refresh_seconds);
    refresh_spin_->setMinimumHeight(36);
    refresh_spin_->setMinimumWidth(220);
    form->addRow("Network Auto-Refresh:", refresh_spin_);

    /* System startup, service & auth controls */
    auto_start_check_ = new QCheckBox("Launch MusicDownloader automatically on system login");
    auto_start_check_->setChecked(settings_.auto_start || SystemIntegration::IsAutoStartEnabled());
    form->addRow("System Startup:", auto_start_check_);

    bg_service_check_ = new QCheckBox("Enable user-level background service mode (minimized startup)");
    bg_service_check_->setChecked(settings_.background_service || SystemIntegration::IsBackgroundServiceEnabled());
    form->addRow("Background Service:", bg_service_check_);

    sys_auth_check_ = new QCheckBox("Require OS user authentication before saving protected settings");
    sys_auth_check_->setChecked(settings_.require_system_auth);
    form->addRow("System Auth:", sys_auth_check_);

    auto* quality_note = new QLabel("Audio output defaults to MP3 at 320 kbps. Transcoding lower-bitrate source streams to 320 kbps does not increase their original audio quality.");
    quality_note->setObjectName("mutedLabel");
    quality_note->setWordWrap(true);
    form->addRow("Audio Note:", quality_note);

    auto* save_btn = new QPushButton("Save Settings");
    save_btn->setObjectName("primaryButton");
    connect(save_btn, &QPushButton::clicked, this, &MainWindow::HandleSaveSettings);
    form->addRow("", save_btn);

    layout->addWidget(settings_card);

    /* Dependencies card */
    auto* dep_card = new QFrame();
    dep_card->setObjectName("card");
    auto* dep_layout = new QFormLayout(dep_card);
    dep_layout->setContentsMargins(20, 20, 20, 20);
    dep_layout->setSpacing(10);

    dep_ytdlp_label_ = new QLabel("Checking...");
    dep_ffmpeg_label_ = new QLabel("Checking...");
    dep_warp_label_ = new QLabel("Checking...");
    dep_ytdlp_label_->setWordWrap(true);
    dep_ffmpeg_label_->setWordWrap(true);
    dep_warp_label_->setWordWrap(true);

    dep_layout->addRow("yt-dlp:", dep_ytdlp_label_);
    dep_layout->addRow("FFmpeg:", dep_ffmpeg_label_);
    dep_layout->addRow("warp-cli (optional):", dep_warp_label_);

    auto* dep_btns = new QHBoxLayout();
    auto* recheck_btn = new QPushButton("Re-check Dependencies");
    connect(recheck_btn, &QPushButton::clicked, this, [this]() { RefreshDependencies(); });
    update_ytdlp_btn_ = new QPushButton("Update yt-dlp");
    update_ytdlp_btn_->setObjectName("primaryButton");
    connect(update_ytdlp_btn_, &QPushButton::clicked, this, &MainWindow::HandleUpdateYtDlp);
    dep_btns->addWidget(recheck_btn);
    dep_btns->addWidget(update_ytdlp_btn_);
    dep_btns->addStretch();
    dep_layout->addRow("", dep_btns);

    layout->addWidget(dep_card);

    auto* copyright = new QLabel("Developed by SyntX34  |  Copyright (C) 2026 SyntX34  |  MIT License");
    copyright->setObjectName("mutedLabel");
    layout->addWidget(copyright);
    layout->addStretch();

    scroll->setWidget(page);
    return scroll;
}

void MainWindow::SwitchPage(int index) {
    pages_->setCurrentIndex(index);
    QPushButton* btns[] = {nav_downloads_, nav_network_, nav_history_, nav_settings_, nav_process_};
    for (int i = 0; i < 5; ++i) {
        btns[i]->setProperty("active", i == index);
        btns[i]->style()->unpolish(btns[i]);
        btns[i]->style()->polish(btns[i]);
    }

    if (proc_timer_) {
        if (index == 4) {
            HandleRefreshProcessViewer();
            proc_timer_->start(1000);
        } else {
            proc_timer_->stop();
        }
    }
}

void MainWindow::ApplyTheme(const QString& theme_name) {
    qApp->setStyleSheet(ThemeManager::StylesheetFor(theme_name));
}

void MainWindow::HandleThemeChanged(const QString& theme) {
    settings_.theme = theme.toStdString();
    ApplyTheme(theme);
    SettingsManager::Save(settings_);
}

void MainWindow::HandlePasteClipboard() {
    QString text = QApplication::clipboard()->text().trimmed();
    if (text.isEmpty()) {
        return;
    }
    if (!url_input_->toPlainText().trimmed().isEmpty()) {
        url_input_->appendPlainText(text);
    } else {
        url_input_->setPlainText(text);
    }
}

void MainWindow::HandleMediaModeChanged() {
    bool is_video = (dl_mode_combo_->currentText() == "Video");
    dl_format_combo_->blockSignals(true);
    dl_quality_combo_->blockSignals(true);
    dl_format_combo_->clear();
    dl_quality_combo_->clear();

    if (is_video) {
        dl_format_combo_->addItems({"mp4", "mkv", "webm", "mov"});
        dl_format_combo_->setCurrentText(QString::fromStdString(settings_.video_format));
        dl_quality_combo_->addItems({"best", "2160p", "1440p", "1080p", "720p", "480p", "360p"});
        dl_quality_combo_->setCurrentText(QString::fromStdString(settings_.video_quality));
    } else {
        dl_format_combo_->addItems({"mp3", "m4a", "flac", "opus", "wav", "aac", "ogg"});
        dl_format_combo_->setCurrentText(QString::fromStdString(settings_.audio_format));
        dl_quality_combo_->addItems({"320 kbps", "256 kbps", "192 kbps", "128 kbps", "96 kbps", "64 kbps"});
        dl_quality_combo_->setCurrentText(QString::number(settings_.audio_bitrate_kbps) + " kbps");
    }

    dl_format_combo_->blockSignals(false);
    dl_quality_combo_->blockSignals(false);
    dl_start_btn_->setText(QString("Download %1 (%2)")
        .arg(dl_format_combo_->currentText().toUpper(), dl_quality_combo_->currentText()));
}

void MainWindow::HandleStartDownload() {
    QString raw = url_input_->toPlainText();
    QStringList lines = raw.split('\n', Qt::SkipEmptyParts);
    std::vector<std::string> urls;
    for (const QString& line : lines) {
        QString trimmed = line.trimmed();
        if (!trimmed.isEmpty()) {
            urls.push_back(trimmed.toStdString());
        }
    }
    if (urls.empty()) {
        QMessageBox::information(this, "No URL", "Please enter or paste at least one URL.");
        return;
    }

    /* Apply selected mode, format, quality, and subtitle options before enqueueing */
    bool is_video = (dl_mode_combo_->currentText() == "Video");
    settings_.media_type = is_video ? "video" : "audio";
    if (is_video) {
        settings_.video_format = dl_format_combo_->currentText().toStdString();
        settings_.video_quality = dl_quality_combo_->currentText().toStdString();
    } else {
        settings_.audio_format = dl_format_combo_->currentText().toStdString();
        settings_.audio_bitrate_kbps = dl_quality_combo_->currentText().split(' ').first().toInt();
    }
    settings_.download_subtitles = dl_subs_check_->isChecked();
    QString sub_lang = dl_sub_lang_combo_->currentText().trimmed();
    settings_.subtitle_lang = sub_lang.isEmpty() ? "en" : sub_lang.toStdString();
    SettingsManager::Save(settings_);
    downloader_->UpdateSettings(settings_);

    bool is_playlist = playlist_checkbox_->isChecked();
    std::string out_dir = settings_.output_dir;
    url_input_->clear();

    if (is_playlist) {
        dl_start_btn_->setEnabled(false);
        dl_start_btn_->setText("Extracting playlist...");
        std::thread([this, urls, out_dir]() {
            downloader_->EnqueueMultiple(urls, true, out_dir);
            QMetaObject::invokeMethod(this, [this]() {
                dl_start_btn_->setEnabled(true);
                HandleMediaModeChanged();
            }, Qt::QueuedConnection);
        }).detach();
    } else {
        downloader_->EnqueueMultiple(urls, false, out_dir);
    }
}

void MainWindow::UpdateTaskRow(const DownloadTask& task) {
    if (queue_empty_label_) {
        queue_empty_label_->hide();
    }

    auto it = queue_rows_.find(task.id);
    if (it == queue_rows_.end()) {
        QueueRowWidgets row;
        row.container = new QFrame();
        row.container->setObjectName("card");
        auto* hbox = new QHBoxLayout(row.container);
        hbox->setContentsMargins(12, 10, 14, 10);
        hbox->setSpacing(12);

        row.thumb_label = new QLabel();
        row.thumb_label->setFixedSize(64, 48);
        row.thumb_label->setAlignment(Qt::AlignCenter);
        row.thumb_label->setStyleSheet("background-color: #0b1120; border: 1px solid #24324a; border-radius: 8px; color: #64748b; font-size: 11px;");
        row.thumb_label->setText("♪");
        hbox->addWidget(row.thumb_label);

        auto* vbox = new QVBoxLayout();
        vbox->setContentsMargins(0, 0, 0, 0);
        vbox->setSpacing(6);

        auto* top = new QHBoxLayout();
        row.title_label = new QLabel(QString::fromUtf8(task.title.c_str()));
        row.title_label->setStyleSheet("font-weight: 600;");
        row.title_label->setWordWrap(true);
        top->addWidget(row.title_label, 1);

        row.retry_btn = new QPushButton("Retry");
        row.retry_btn->hide();
        uint64_t tid = task.id;
        connect(row.retry_btn, &QPushButton::clicked, this, [this, tid]() {
            downloader_->RetryTask(tid);
        });
        top->addWidget(row.retry_btn);

        row.cancel_btn = new QPushButton("Cancel");
        row.cancel_btn->setObjectName("dangerButton");
        connect(row.cancel_btn, &QPushButton::clicked, this, [this, tid]() {
            downloader_->CancelTask(tid);
        });
        top->addWidget(row.cancel_btn);
        vbox->addLayout(top);

        row.progress_bar = new QProgressBar();
        row.progress_bar->setRange(0, 100);
        vbox->addWidget(row.progress_bar);

        row.meta_label = new QLabel();
        row.meta_label->setObjectName("mutedLabel");
        vbox->addWidget(row.meta_label);

        hbox->addLayout(vbox, 1);

        /* Insert above the trailing stretch */
        queue_layout_->insertWidget(queue_layout_->count() - 1, row.container);
        it = queue_rows_.emplace(task.id, row).first;
    }

    auto& row = it->second;
    row.status = task.status;
    row.title_text = QString::fromUtf8(task.title.c_str());
    row.url_text = QString::fromUtf8(task.url.c_str());
    row.title_label->setText(row.title_text);
    row.progress_bar->setValue(static_cast<int>(task.progress_percent));

    if (!row.thumb_requested && !task.thumbnail_url.empty()) {
        row.thumb_requested = true;
        LoadThumbnailAsync(task.id, task.thumbnail_url);
    }

    QString status_str = QString::fromStdString(DownloadStatusToString(task.status));
    QString meta = status_str;
    if (!task.speed.empty()) {
        meta += "  |  " + QString::fromStdString(task.speed);
    }
    if (!task.file_size.empty()) {
        meta += "  |  " + QString::fromStdString(task.file_size);
    }
    if (!task.eta.empty()) {
        meta += "  |  ETA " + QString::fromStdString(task.eta);
    }
    if (!task.error_message.empty()) {
        meta += "  |  " + QString::fromStdString(task.error_message);
    }
    row.meta_label->setText(meta);

    bool active = (task.status == DownloadStatus::Queued ||
                   task.status == DownloadStatus::Downloading ||
                   task.status == DownloadStatus::Converting);
    row.cancel_btn->setVisible(active);
    row.retry_btn->setVisible(task.status == DownloadStatus::Failed || task.status == DownloadStatus::Cancelled);

    ApplyQueueFilter();
}

void MainWindow::LoadThumbnailAsync(uint64_t task_id, const std::string& thumb_url) {
    std::thread([this, task_id, thumb_url]() {
        auto resp = NetworkClient::HttpGet(thumb_url, 6000);
        if (!resp.ok || resp.body.empty()) {
            return;
        }
        QByteArray bytes(resp.body.data(), static_cast<int>(resp.body.size()));
        QMetaObject::invokeMethod(this, [this, task_id, bytes]() {
            auto it = queue_rows_.find(task_id);
            if (it == queue_rows_.end() || !it->second.thumb_label) {
                return;
            }
            QPixmap pix;
            if (pix.loadFromData(bytes)) {
                QPixmap scaled = pix.scaled(64, 48, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
                it->second.thumb_label->setText("");
                it->second.thumb_label->setPixmap(scaled);
            }
        }, Qt::QueuedConnection);
    }).detach();
}

void MainWindow::ApplyQueueFilter() {
    int total = 0;
    int queued = 0;
    int finished = 0;
    int failed = 0;

    QString query = queue_search_edit_ ? queue_search_edit_->text().trimmed().toLower() : QString();

    for (auto& kv : queue_rows_) {
        auto& row = kv.second;
        ++total;
        bool is_queued = (row.status == DownloadStatus::Queued ||
                          row.status == DownloadStatus::Downloading ||
                          row.status == DownloadStatus::Converting);
        bool is_finished = (row.status == DownloadStatus::Completed ||
                            row.status == DownloadStatus::Skipped);
        bool is_failed = (row.status == DownloadStatus::Failed ||
                          row.status == DownloadStatus::Cancelled);

        if (is_queued) ++queued;
        else if (is_finished) ++finished;
        else if (is_failed) ++failed;

        bool match_tab = (active_queue_filter_ == 0) ||
                         (active_queue_filter_ == 1 && is_queued) ||
                         (active_queue_filter_ == 2 && is_finished) ||
                         (active_queue_filter_ == 3 && is_failed);

        bool match_search = query.isEmpty() ||
                            row.title_text.toLower().contains(query) ||
                            row.url_text.toLower().contains(query);

        row.container->setVisible(match_tab && match_search);
    }

    if (queue_count_label_) {
        queue_count_label_->setText(QString("Download Queue (%1)").arg(total));
    }
    if (filter_all_btn_) filter_all_btn_->setText(QString("All (%1)").arg(total));
    if (filter_queued_btn_) filter_queued_btn_->setText(QString("Queued (%1)").arg(queued));
    if (filter_finished_btn_) filter_finished_btn_->setText(QString("Finished (%1)").arg(finished));
    if (filter_failed_btn_) filter_failed_btn_->setText(QString("Failed (%1)").arg(failed));

    QPushButton* fbtns[] = {filter_all_btn_, filter_queued_btn_, filter_finished_btn_, filter_failed_btn_};
    for (int i = 0; i < 4; ++i) {
        if (fbtns[i]) {
            fbtns[i]->setObjectName(i == active_queue_filter_ ? "primaryButton" : "");
            fbtns[i]->style()->unpolish(fbtns[i]);
            fbtns[i]->style()->polish(fbtns[i]);
        }
    }
}

void MainWindow::HandleRefreshNetwork() {
    net_refresh_btn_->setEnabled(false);
    net_refresh_btn_->setText("Refreshing...");

    std::thread([this]() {
        NetworkInfo info = WarpDetector::InspectNetwork();
        QMetaObject::invokeMethod(this, [this, info]() {
            UpdateNetworkDisplay(info);
            net_refresh_btn_->setEnabled(true);
            net_refresh_btn_->setText("Refresh Now");
        }, Qt::QueuedConnection);
    }).detach();
}

void MainWindow::UpdateNetworkDisplay(const NetworkInfo& info) {
    QString status = QString::fromStdString(WarpStatusToString(info.warp_status));
    net_warp_value_->setText(status);
    net_ipv4_value_->setText(QString::fromStdString(info.ipv4));
    net_ipv6_value_->setText(QString::fromStdString(info.ipv6));
    net_country_value_->setText(QString::fromStdString(info.country));
    net_isp_value_->setText(QString::fromStdString(info.isp));
    net_note_label_->setText(QString::fromStdString(info.error_message));

    if (info.warp_status == WarpStatus::Connected) {
        sidebar_warp_badge_->setText("WARP: Connected");
        sidebar_warp_badge_->setStyleSheet("padding: 8px 10px; border-radius: 8px; background-color: #064e3b; color: #6ee7b7; font-weight: 600;");
    } else if (info.warp_status == WarpStatus::Disconnected) {
        sidebar_warp_badge_->setText("WARP: Disconnected");
        sidebar_warp_badge_->setStyleSheet("padding: 8px 10px; border-radius: 8px; background-color: #7f1d1d; color: #fca5a5; font-weight: 600;");
    } else {
        sidebar_warp_badge_->setText("WARP: Unknown");
        sidebar_warp_badge_->setStyleSheet("padding: 8px 10px; border-radius: 8px; background-color: #334155; color: #cbd5e1; font-weight: 600;");
    }
}

void MainWindow::RefreshHistoryTable() {
    auto entries = HistoryManager::Load();
    history_table_->setRowCount(static_cast<int>(entries.size()));
    for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
        const auto& e = entries[entries.size() - 1 - i];
        history_table_->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(e.timestamp)));
        history_table_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(e.title)));
        history_table_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(e.status)));
        history_table_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(e.url)));
    }
}

void MainWindow::HandleClearHistory() {
    HistoryManager::Clear();
    RefreshHistoryTable();
}

void MainWindow::HandleBrowseOutputDir() {
    QString dir = QFileDialog::getExistingDirectory(this, "Select Download Directory", output_dir_edit_->text());
    if (!dir.isEmpty()) {
        output_dir_edit_->setText(dir);
    }
}

void MainWindow::HandleSaveSettings() {
    if (settings_.require_system_auth) {
        if (!SystemIntegration::AuthenticateUser("Confirm your identity to update MusicDownloader settings.")) {
            QMessageBox::warning(this, "Authentication Required", "Settings were not saved because authentication was cancelled.");
            return;
        }
    }

    settings_.output_dir = output_dir_edit_->text().trimmed().toStdString();
    settings_.filename_template = filename_template_edit_->text().trimmed().toStdString();
    if (settings_.filename_template.empty()) {
        settings_.filename_template = "%(title)s";
    }
    settings_.strip_quality_tags = strip_quality_check_->isChecked();
    settings_.audio_bitrate_kbps = bitrate_combo_->currentText().toInt();
    settings_.custom_artist = custom_artist_edit_->text().trimmed().toStdString();
    settings_.custom_album = custom_album_edit_->text().trimmed().toStdString();
    settings_.custom_genre = custom_genre_edit_->text().trimmed().toStdString();
    settings_.custom_year = custom_year_edit_->text().trimmed().toStdString();
    settings_.prevent_duplicates = dup_check_->isChecked();
    settings_.embed_metadata = meta_check_->isChecked();
    settings_.embed_thumbnail = thumb_check_->isChecked();
    settings_.max_retries = retries_spin_->value();
    settings_.max_concurrent_downloads = concurrent_spin_->value();
    settings_.network_refresh_seconds = refresh_spin_->value();
    settings_.auto_start = auto_start_check_->isChecked();
    settings_.background_service = bg_service_check_->isChecked();
    settings_.require_system_auth = sys_auth_check_->isChecked();
    settings_.theme = theme_combo_->currentText().toStdString();

    SystemIntegration::SetAutoStart(settings_.auto_start);
    SystemIntegration::SetBackgroundService(settings_.background_service);

    SettingsManager::Save(settings_);
    downloader_->UpdateSettings(settings_);

    if (settings_.network_refresh_seconds > 0) {
        net_timer_->start(settings_.network_refresh_seconds * 1000);
    } else {
        net_timer_->stop();
    }

    QMessageBox::information(this, "Settings Saved", "Your settings and system preferences have been saved.");
}

void MainWindow::RefreshDependencies() {
    std::thread([this]() {
        auto ytdlp = DependencyManager::CheckYtDlp();
        auto ffmpeg = DependencyManager::CheckFfmpeg();
        auto warp = DependencyManager::CheckWarpCli();

        QMetaObject::invokeMethod(this, [this, ytdlp, ffmpeg, warp]() {
            auto format = [](const DependencyInfo& d) {
                if (d.found) {
                    return QString("Installed (%1)").arg(QString::fromStdString(d.version));
                }
                return QString("Missing - %1").arg(QString::fromStdString(d.install_hint));
            };
            dep_ytdlp_label_->setText(format(ytdlp));
            dep_ffmpeg_label_->setText(format(ffmpeg));
            dep_warp_label_->setText(format(warp));
        }, Qt::QueuedConnection);
    }).detach();
}

void MainWindow::HandleUpdateYtDlp() {
    update_ytdlp_btn_->setEnabled(false);
    update_ytdlp_btn_->setText("Updating...");

    std::thread([this]() {
        std::string last_msg;
        bool ok = DependencyManager::UpdateYtDlp([&](const std::string& line) {
            last_msg = line;
        });
        QMetaObject::invokeMethod(this, [this, ok, last_msg]() {
            update_ytdlp_btn_->setEnabled(true);
            update_ytdlp_btn_->setText("Update yt-dlp");
            RefreshDependencies();
            QMessageBox::information(
                this,
                "yt-dlp Update",
                ok ? QString("yt-dlp update finished.\n%1").arg(QString::fromStdString(last_msg))
                   : "Failed to update yt-dlp. Ensure yt-dlp is installed and writable.");
        }, Qt::QueuedConnection);
    }).detach();
}

QWidget* MainWindow::BuildProcessPage() {
    auto* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    auto* header = new QLabel("Process Viewer");
    header->setObjectName("pageHeader");
    layout->addWidget(header);

    auto* sub = new QLabel("What MusicDownloader is using right now: its own process and any helpers it has started. Updated every second while this page is open.");
    sub->setObjectName("mutedLabel");
    sub->setWordWrap(true);
    layout->addWidget(sub);

    /* 4 summary stat cards */
    auto* stats_row = new QHBoxLayout();
    stats_row->setSpacing(12);
    auto make_stat_card = [&](const QString& caption, QLabel*& value_out) {
        auto* card = new QFrame();
        card->setObjectName("card");
        auto* vbox = new QVBoxLayout(card);
        vbox->setContentsMargins(16, 14, 16, 14);
        vbox->setSpacing(4);

        value_out = new QLabel("...");
        value_out->setStyleSheet("font-size: 20px; font-weight: 700;");
        auto* lbl = new QLabel(caption);
        lbl->setObjectName("mutedLabel");
        vbox->addWidget(value_out);
        vbox->addWidget(lbl);
        stats_row->addWidget(card, 1);
    };

    make_stat_card("Memory", proc_mem_card_);
    make_stat_card("In RAM, with shared", proc_ram_card_);
    make_stat_card("Processor", proc_cpu_card_);
    make_stat_card("Threads", proc_threads_card_);
    layout->addLayout(stats_row);

    /* 2 live 1-minute sparkline graphs */
    auto* graphs_row = new QHBoxLayout();
    graphs_row->setSpacing(12);
    proc_mem_graph_ = new MetricGraphWidget("Memory, last minute", "MB", QColor("#6366f1"), page);
    proc_mem_graph_->SetCeiling(50.0);
    proc_cpu_graph_ = new MetricGraphWidget("Processor, last minute", "%", QColor("#10b981"), page);
    proc_cpu_graph_->SetCeiling(25.0);
    graphs_row->addWidget(proc_mem_graph_, 1);
    graphs_row->addWidget(proc_cpu_graph_, 1);
    layout->addLayout(graphs_row);

    /* Processes table */
    auto* proc_hdr = new QLabel("Processes");
    proc_hdr->setStyleSheet("font-size: 15px; font-weight: 600;");
    layout->addWidget(proc_hdr);

    proc_table_ = new QTableWidget(0, 5);
    proc_table_->setHorizontalHeaderLabels({"Name", "PID", "Processor", "Memory", "Threads"});
    proc_table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    proc_table_->setAlternatingRowColors(true);
    proc_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    proc_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    proc_table_->setMaximumHeight(160);
    layout->addWidget(proc_table_);

    /* Detailed metrics card */
    auto* detail_hdr = new QLabel("MusicDownloader in detail");
    detail_hdr->setStyleSheet("font-size: 15px; font-weight: 600;");
    layout->addWidget(detail_hdr);

    auto* detail_card = new QFrame();
    detail_card->setObjectName("card");
    auto* detail_form = new QFormLayout(detail_card);
    detail_form->setContentsMargins(20, 16, 20, 16);
    detail_form->setSpacing(10);

    proc_commit_val_ = new QLabel("...");
    proc_peak_val_ = new QLabel("...");
    proc_cputime_val_ = new QLabel("...");
    proc_handles_val_ = new QLabel("...");
    proc_uptime_val_ = new QLabel("...");

    detail_form->addRow("Reserved memory (commit):", proc_commit_val_);
    detail_form->addRow("Most in RAM since it started:", proc_peak_val_);
    detail_form->addRow("Processor time used:", proc_cputime_val_);
    detail_form->addRow("Handles:", proc_handles_val_);
    detail_form->addRow("Running for:", proc_uptime_val_);
    layout->addWidget(detail_card);

    /* Free unused memory action */
    auto* free_row = new QHBoxLayout();
    auto* free_btn = new QPushButton("Free unused memory");
    connect(free_btn, &QPushButton::clicked, this, &MainWindow::HandleFreeUnusedMemory);
    free_row->addWidget(free_btn);
    proc_free_status_ = new QLabel("");
    proc_free_status_->setObjectName("mutedLabel");
    free_row->addWidget(proc_free_status_);
    free_row->addStretch();
    layout->addLayout(free_row);

    auto* free_note = new QLabel("Hands memory MusicDownloader isn't using back to the OS. MusicDownloader also does this by itself when it has been quiet for a while.");
    free_note->setObjectName("mutedLabel");
    free_note->setWordWrap(true);
    layout->addWidget(free_note);
    layout->addStretch();

    scroll->setWidget(page);
    return scroll;
}

void MainWindow::HandleRefreshProcessViewer() {
    auto format_mb = [](uint64_t bytes) {
        return QString::number(static_cast<double>(bytes) / (1024.0 * 1024.0), 'f', 1) + " MB";
    };

    ProcessStats self = ProcessMonitor::GetSelfStats();
    auto children = ProcessMonitor::GetTrackedChildrenStats();

    double mem_mb = static_cast<double>(self.private_memory_bytes) / (1024.0 * 1024.0);
    proc_mem_card_->setText(format_mb(self.private_memory_bytes));
    proc_ram_card_->setText(format_mb(self.working_set_bytes));
    proc_cpu_card_->setText(QString::number(self.cpu_percent, 'f', 1) + "%");
    proc_threads_card_->setText(QString::number(self.thread_count));

    proc_mem_graph_->AddSample(mem_mb);
    proc_cpu_graph_->AddSample(self.cpu_percent);

    proc_commit_val_->setText(format_mb(self.commit_bytes));
    proc_peak_val_->setText(format_mb(self.peak_working_set_bytes));
    proc_cputime_val_->setText(QString::number(self.cpu_time_seconds, 'f', 1) + " s");
    proc_handles_val_->setText(QString::number(self.handle_count));

    uint64_t mins = self.uptime_seconds / 60;
    uint64_t secs = self.uptime_seconds % 60;
    proc_uptime_val_->setText(QString("%1 min %2 s").arg(mins).arg(secs));

    std::vector<ProcessStats> all_procs;
    all_procs.reserve(1 + children.size());
    all_procs.push_back(self);
    for (const auto& c : children) {
        all_procs.push_back(c);
    }

    proc_table_->setRowCount(static_cast<int>(all_procs.size()));
    for (int i = 0; i < static_cast<int>(all_procs.size()); ++i) {
        const auto& p = all_procs[static_cast<size_t>(i)];
        auto set_cell = [&](int col, const QString& text) {
            QTableWidgetItem* item = proc_table_->item(i, col);
            if (!item) {
                item = new QTableWidgetItem();
                proc_table_->setItem(i, col, item);
            }
            item->setText(text);
        };
        set_cell(0, QString::fromStdString(p.name));
        set_cell(1, QString::number(p.pid));
        set_cell(2, QString::number(p.cpu_percent, 'f', 1) + "%");
        set_cell(3, format_mb(p.private_memory_bytes));
        set_cell(4, QString::number(p.thread_count));
    }
}

void MainWindow::HandleRunBenchmark() {
    benchmark_btn_->setEnabled(false);
    benchmark_btn_->setText("Benchmarking...");
    benchmark_result_label_->setText("Testing CPU, RAM, and network speed...");

    std::thread([this]() {
        BenchmarkResult bm = SystemBenchmark::Run(true);
        QMetaObject::invokeMethod(this, [this, bm]() {
            concurrent_spin_->setValue(bm.recommended_concurrency);
            settings_.max_concurrent_downloads = bm.recommended_concurrency;
            SettingsManager::Save(settings_);
            downloader_->UpdateSettings(settings_);
            benchmark_result_label_->setText(QString::fromStdString(bm.summary));
            benchmark_btn_->setEnabled(true);
            benchmark_btn_->setText("Benchmark && Auto-Set");
        }, Qt::QueuedConnection);
    }).detach();
}

void MainWindow::HandleFreeUnusedMemory() {
    ProcessMonitor::FreeUnusedMemory();
    proc_free_status_->setText("Unused memory released to OS.");
    HandleRefreshProcessViewer();
}

} /* namespace musicdl */
