#include "theme.hpp"

namespace musicdl {

QString ThemeManager::DarkStylesheet() {
    return R"(
        QMainWindow, QWidget#centralWidget {
            background-color: #0f172a;
            color: #e2e8f0;
            font-family: "Segoe UI", "Inter", "San Francisco", sans-serif;
            font-size: 13px;
        }
        QFrame#sidebar {
            background-color: #111827;
            border-right: 1px solid #1e293b;
        }
        QLabel#appTitle {
            font-size: 18px;
            font-weight: 700;
            color: #f8fafc;
        }
        QLabel#pageHeader {
            font-size: 20px;
            font-weight: 700;
            color: #f8fafc;
        }
        QLabel#mutedLabel {
            color: #94a3b8;
        }
        QPushButton#navButton {
            text-align: left;
            padding: 10px 14px;
            border: none;
            border-radius: 8px;
            color: #cbd5e1;
            background-color: transparent;
            font-weight: 500;
        }
        QPushButton#navButton:hover {
            background-color: #1e293b;
            color: #ffffff;
        }
        QPushButton#navButton[active="true"] {
            background-color: #4f46e5;
            color: #ffffff;
            font-weight: 600;
        }
        QFrame#card {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-radius: 12px;
        }
        QLineEdit, QPlainTextEdit, QComboBox, QSpinBox {
            background-color: #0f172a;
            color: #f8fafc;
            border: 1px solid #334155;
            border-radius: 8px;
            padding: 8px 10px;
        }
        QLineEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QSpinBox:focus {
            border: 1px solid #6366f1;
        }
        QPushButton {
            background-color: #334155;
            color: #f8fafc;
            border: none;
            border-radius: 8px;
            padding: 8px 14px;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: #475569;
        }
        QPushButton#primaryButton {
            background-color: #4f46e5;
            color: #ffffff;
            font-weight: 600;
        }
        QPushButton#primaryButton:hover {
            background-color: #6366f1;
        }
        QPushButton#dangerButton {
            background-color: #dc2626;
            color: #ffffff;
        }
        QPushButton#dangerButton:hover {
            background-color: #ef4444;
        }
        QProgressBar {
            background-color: #0f172a;
            border: 1px solid #334155;
            border-radius: 6px;
            text-align: center;
            color: #f8fafc;
            height: 18px;
        }
        QProgressBar::chunk {
            background-color: #4f46e5;
            border-radius: 5px;
        }
        QTableWidget {
            background-color: #1e293b;
            alternate-background-color: #172033;
            color: #e2e8f0;
            gridline-color: #334155;
            border: 1px solid #334155;
            border-radius: 10px;
        }
        QHeaderView::section {
            background-color: #0f172a;
            color: #94a3b8;
            padding: 8px;
            border: none;
            border-bottom: 1px solid #334155;
            font-weight: 600;
        }
        QScrollArea {
            border: none;
            background-color: transparent;
        }
    )";
}

QString ThemeManager::LightStylesheet() {
    return R"(
        QMainWindow, QWidget#centralWidget {
            background-color: #f8fafc;
            color: #0f172a;
            font-family: "Segoe UI", "Inter", "San Francisco", sans-serif;
            font-size: 13px;
        }
        QFrame#sidebar {
            background-color: #ffffff;
            border-right: 1px solid #e2e8f0;
        }
        QLabel#appTitle {
            font-size: 18px;
            font-weight: 700;
            color: #0f172a;
        }
        QLabel#pageHeader {
            font-size: 20px;
            font-weight: 700;
            color: #0f172a;
        }
        QLabel#mutedLabel {
            color: #64748b;
        }
        QPushButton#navButton {
            text-align: left;
            padding: 10px 14px;
            border: none;
            border-radius: 8px;
            color: #334155;
            background-color: transparent;
            font-weight: 500;
        }
        QPushButton#navButton:hover {
            background-color: #f1f5f9;
            color: #0f172a;
        }
        QPushButton#navButton[active="true"] {
            background-color: #4f46e5;
            color: #ffffff;
            font-weight: 600;
        }
        QFrame#card {
            background-color: #ffffff;
            border: 1px solid #e2e8f0;
            border-radius: 12px;
        }
        QLineEdit, QPlainTextEdit, QComboBox, QSpinBox {
            background-color: #ffffff;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            padding: 8px 10px;
        }
        QLineEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QSpinBox:focus {
            border: 1px solid #4f46e5;
        }
        QPushButton {
            background-color: #e2e8f0;
            color: #0f172a;
            border: none;
            border-radius: 8px;
            padding: 8px 14px;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: #cbd5e1;
        }
        QPushButton#primaryButton {
            background-color: #4f46e5;
            color: #ffffff;
            font-weight: 600;
        }
        QPushButton#primaryButton:hover {
            background-color: #4338ca;
        }
        QPushButton#dangerButton {
            background-color: #dc2626;
            color: #ffffff;
        }
        QPushButton#dangerButton:hover {
            background-color: #b91c1c;
        }
        QProgressBar {
            background-color: #e2e8f0;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            text-align: center;
            color: #0f172a;
            height: 18px;
        }
        QProgressBar::chunk {
            background-color: #4f46e5;
            border-radius: 5px;
        }
        QTableWidget {
            background-color: #ffffff;
            alternate-background-color: #f8fafc;
            color: #0f172a;
            gridline-color: #e2e8f0;
            border: 1px solid #e2e8f0;
            border-radius: 10px;
        }
        QHeaderView::section {
            background-color: #f1f5f9;
            color: #475569;
            padding: 8px;
            border: none;
            border-bottom: 1px solid #e2e8f0;
            font-weight: 600;
        }
        QScrollArea {
            border: none;
            background-color: transparent;
        }
    )";
}

QString ThemeManager::StylesheetFor(const QString& theme_name) {
    return (theme_name == "light") ? LightStylesheet() : DarkStylesheet();
}

} /* namespace musicdl */
