#ifndef __TKC_UI_SETTING_CSETTINGEDITORPAGE_H__
#define __TKC_UI_SETTING_CSETTINGEDITORPAGE_H__

#include "CSettingPageBase.h"
#include <QtCore/qjsonobject.h>
#include <UiResource/CCodeColorScheme.h>

class QComboBox;
class QPushButton;
class QListWidget;
class QListWidgetItem;

namespace tkb { class CComboBox; class CLabel; class CWidget; class CColorPickerPopup; }

namespace tkc
{
    class CCodeEditor;
    class CPythonHighlighter;

    class CSettingEditorPage : public CSettingPageBase
    {
        Q_OBJECT
    public:
        CSettingEditorPage(QWidget* parent = nullptr);
        virtual ~CSettingEditorPage();

        void applySettings() override;
        void reloadStaging() override;

    private slots:
        void onLanguageChanged();
        void onSchemeChanged();
        void onRestoreDefault();
        void onFontChanged();
        void onElementSelected();
        void onStyleToggled();
        void onFgColorClicked();
        void onBgColorClicked();
        void onColorPicked(const QColor& color);
        void onTransparentPicked();

    private:
        // UI 构建
        void buildSplitArea();
        void updateStyleControls();
        void updateColorButtons();
        void updatePreview();

        // 颜色选择器
        void showColorPicker(QPushButton* btn, bool isBackground);

        // Staging 辅助
        QString stagingGet(const QString& key, const QString& def = QString()) const;
        void stagingSet(const QString& key, const QString& val);
        void stagingRemove(const QString& key);
        SCodeColors resolveColorsFromStaging() const;
        void loadFromSettings();

        // 元素样式 staging 辅助
        QColor getElemFgColor(const QString& elem) const;
        QColor getElemBgColor(const QString& elem) const;
        bool getElemStyle(const QString& elem, const QString& attr) const;

        // ── 成员 ──
        tkb::CComboBox*        m_pLangCombo;
        tkb::CComboBox*        m_pSchemeCombo;
        QPushButton*           m_pRestoreBtn;

        tkb::CComboBox*        m_pFontCombo;
        tkb::CComboBox*        m_pSizeCombo;

        QListWidget*           m_pElementList;
        tkb::CLabel*           m_pElementNameLabel;
        tkb::CLabel*           m_pElementHintLabel;
        QPushButton*           m_pBoldBtn;
        QPushButton*           m_pItalicBtn;
        QPushButton*           m_pUnderlineBtn;
        QPushButton*           m_pFgColorBtn;
        QPushButton*           m_pBgColorBtn;

        CCodeEditor*           m_pPreview;
        CPythonHighlighter*    m_pPreviewHL;

        tkb::CColorPickerPopup* m_pColorPopup;
        bool                   m_bEditingBg;

        QJsonObject            m_staging;
    };
}

#endif // __TKC_UI_SETTING_CSETTINGEDITORPAGE_H__
