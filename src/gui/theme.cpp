#include "theme.hpp"

namespace musicdl {

QString ThemeManager::DarkStylesheet() {
    return R"(
        * {
            font-family: "Segoe UI", "Inter", "SF Pro Display", "Ubuntu", sans-serif;
            font-size: 13px;
            outline: none;
        }
        QMainWindow, QWidget#centralWidget {
            background-color: #0b1120;
            color: #f1f5f9;
        }
        QScrollArea, QScrollArea > QWidget > QWidget {
            background-color: transparent;
            border: none;
        }
        QFrame#sidebar {
            background-color: #0f172a;
            border-right: 1px solid #1e293b;
        }
        QLabel#appTitle {
            font-size: 19px;
            font-weight: 700;
            color: #f8fafc;
            letter-spacing: 0.3px;
        }
        QLabel#pageHeader {
            font-size: 22px;
            font-weight: 700;
            color: #f8fafc;
        }
        QLabel#mutedLabel {
            color: #94a3b8;
            font-size: 12.5px;
        }
        QPushButton#navButton {
            text-align: left;
            padding: 11px 16px;
            border: 1px solid transparent;
            border-radius: 10px;
            color: #cbd5e1;
            background-color: transparent;
            font-weight: 500;
            font-size: 13.5px;
        }
        QPushButton#navButton:hover {
            background-color: #1e293b;
            color: #ffffff;
        }
        QPushButton#navButton[active="true"] {
            background-color: #4f46e5;
            border: 1px solid #6366f1;
            color: #ffffff;
            font-weight: 600;
        }
        QFrame#card {
            background-color: #131c31;
            border: 1px solid #24324a;
            border-radius: 14px;
        }
        QLineEdit, QPlainTextEdit, QComboBox, QSpinBox {
            background-color: #0b1120;
            color: #f8fafc;
            border: 1px solid #2d3c56;
            border-radius: 9px;
            padding: 6px 12px;
            min-height: 24px;
            selection-background-color: #4f46e5;
            selection-color: #ffffff;
        }
        QSpinBox {
            min-height: 34px;
            padding: 4px 10px;
            font-size: 13.5px;
        }
        QSpinBox::up-button, QSpinBox::down-button {
            width: 24px;
            border: none;
            background-color: #1e293b;
        }
        QSpinBox::up-button:hover, QSpinBox::down-button:hover {
            background-color: #334155;
        }
        QLineEdit:hover, QPlainTextEdit:hover, QComboBox:hover, QSpinBox:hover {
            border: 1px solid #475569;
        }
        QLineEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QSpinBox:focus {
            border: 1.5px solid #6366f1;
        }
        QComboBox::drop-down {
            border: none;
            width: 24px;
        }
        QComboBox QAbstractItemView {
            background-color: #131c31;
            color: #f1f5f9;
            border: 1px solid #334155;
            selection-background-color: #4f46e5;
            selection-color: #ffffff;
            padding: 4px;
        }
        QCheckBox {
            spacing: 8px;
            color: #e2e8f0;
        }
        QCheckBox::indicator {
            width: 17px;
            height: 17px;
            border-radius: 5px;
            border: 1.5px solid #475569;
            background-color: #0b1120;
        }
        QCheckBox::indicator:hover {
            border-color: #6366f1;
        }
        QCheckBox::indicator:checked {
            background-color: #4f46e5;
            border-color: #6366f1;
        }
        QPushButton {
            background-color: #1e293b;
            color: #f1f5f9;
            border: 1px solid #334155;
            border-radius: 9px;
            padding: 8px 16px;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: #334155;
            border-color: #475569;
        }
        QPushButton:pressed {
            background-color: #0f172a;
        }
        QPushButton#primaryButton {
            background-color: #4f46e5;
            border: 1px solid #6366f1;
            color: #ffffff;
            font-weight: 600;
        }
        QPushButton#primaryButton:hover {
            background-color: #6366f1;
        }
        QPushButton#primaryButton:pressed {
            background-color: #4338ca;
        }
        QPushButton#dangerButton {
            background-color: #b91c1c;
            border: 1px solid #dc2626;
            color: #ffffff;
            font-weight: 600;
        }
        QPushButton#dangerButton:hover {
            background-color: #dc2626;
        }
        QProgressBar {
            background-color: #0b1120;
            border: 1px solid #24324a;
            border-radius: 7px;
            text-align: center;
            color: #f8fafc;
            font-weight: 600;
            height: 18px;
        }
        QProgressBar::chunk {
            background-color: #6366f1;
            border-radius: 6px;
        }
        QTableWidget {
            background-color: #131c31;
            alternate-background-color: #0f172a;
            color: #f1f5f9;
            gridline-color: #1e293b;
            border: 1px solid #24324a;
            border-radius: 12px;
            selection-background-color: #312e81;
            selection-color: #ffffff;
        }
        QTableWidget::item {
            padding: 6px 10px;
        }
        QHeaderView::section {
            background-color: #0f172a;
            color: #94a3b8;
            padding: 9px 10px;
            border: none;
            border-bottom: 1px solid #24324a;
            font-weight: 600;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 8px;
            margin: 2px 0;
        }
        QScrollBar::handle:vertical {
            background: #334155;
            border-radius: 4px;
            min-height: 28px;
        }
        QScrollBar::handle:vertical:hover {
            background: #475569;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
    )";
}

QString ThemeManager::LightStylesheet() {
    return R"(
        * {
            font-family: "Segoe UI", "Inter", "SF Pro Display", "Ubuntu", sans-serif;
            font-size: 13px;
            outline: none;
        }
        QMainWindow, QWidget#centralWidget {
            background-color: #f8fafc;
            color: #0f172a;
        }
        QScrollArea, QScrollArea > QWidget > QWidget {
            background-color: transparent;
            border: none;
        }
        QFrame#sidebar {
            background-color: #ffffff;
            border-right: 1px solid #e2e8f0;
        }
        QLabel#appTitle {
            font-size: 19px;
            font-weight: 700;
            color: #0f172a;
            letter-spacing: 0.3px;
        }
        QLabel#pageHeader {
            font-size: 22px;
            font-weight: 700;
            color: #0f172a;
        }
        QLabel#mutedLabel {
            color: #64748b;
            font-size: 12.5px;
        }
        QPushButton#navButton {
            text-align: left;
            padding: 11px 16px;
            border: 1px solid transparent;
            border-radius: 10px;
            color: #334155;
            background-color: transparent;
            font-weight: 500;
            font-size: 13.5px;
        }
        QPushButton#navButton:hover {
            background-color: #f1f5f9;
            color: #0f172a;
        }
        QPushButton#navButton[active="true"] {
            background-color: #4f46e5;
            border: 1px solid #4338ca;
            color: #ffffff;
            font-weight: 600;
        }
        QFrame#card {
            background-color: #ffffff;
            border: 1px solid #e2e8f0;
            border-radius: 14px;
        }
        QLineEdit, QPlainTextEdit, QComboBox, QSpinBox {
            background-color: #ffffff;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 9px;
            padding: 6px 12px;
            min-height: 24px;
            selection-background-color: #4f46e5;
            selection-color: #ffffff;
        }
        QSpinBox {
            min-height: 34px;
            padding: 4px 10px;
            font-size: 13.5px;
        }
        QSpinBox::up-button, QSpinBox::down-button {
            width: 24px;
            border: none;
            background-color: #f1f5f9;
        }
        QSpinBox::up-button:hover, QSpinBox::down-button:hover {
            background-color: #e2e8f0;
        }
        QLineEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QSpinBox:focus {
            border: 1.5px solid #4f46e5;
        }
        QCheckBox {
            spacing: 8px;
            color: #1e293b;
        }
        QCheckBox::indicator {
            width: 17px;
            height: 17px;
            border-radius: 5px;
            border: 1.5px solid #94a3b8;
            background-color: #ffffff;
        }
        QCheckBox::indicator:checked {
            background-color: #4f46e5;
            border-color: #4f46e5;
        }
        QPushButton {
            background-color: #f1f5f9;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 9px;
            padding: 8px 16px;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: #e2e8f0;
        }
        QPushButton#primaryButton {
            background-color: #4f46e5;
            border: 1px solid #4338ca;
            color: #ffffff;
            font-weight: 600;
        }
        QPushButton#primaryButton:hover {
            background-color: #4338ca;
        }
        QPushButton#dangerButton {
            background-color: #dc2626;
            border: 1px solid #b91c1c;
            color: #ffffff;
            font-weight: 600;
        }
        QPushButton#dangerButton:hover {
            background-color: #b91c1c;
        }
        QProgressBar {
            background-color: #e2e8f0;
            border: 1px solid #cbd5e1;
            border-radius: 7px;
            text-align: center;
            color: #0f172a;
            font-weight: 600;
            height: 18px;
        }
        QProgressBar::chunk {
            background-color: #4f46e5;
            border-radius: 6px;
        }
        QTableWidget {
            background-color: #ffffff;
            alternate-background-color: #f8fafc;
            color: #0f172a;
            gridline-color: #e2e8f0;
            border: 1px solid #e2e8f0;
            border-radius: 12px;
        }
        QHeaderView::section {
            background-color: #f1f5f9;
            color: #475569;
            padding: 9px 10px;
            border: none;
            border-bottom: 1px solid #e2e8f0;
            font-weight: 600;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 8px;
            margin: 2px 0;
        }
        QScrollBar::handle:vertical {
            background: #cbd5e1;
            border-radius: 4px;
            min-height: 28px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
    )";
}

QString ThemeManager::StylesheetFor(const QString& theme_name) {
    return (theme_name == "light") ? LightStylesheet() : DarkStylesheet();
}

} /* namespace musicdl */
