/**
 *  @file    CSettingView.h
 *  @brief   设置页面 QML 视图 - 通用/外观/行情/交易/快捷键/关于
 *  @author  hxp
 *  @since   2026-12-21
 *
 *  重构说明（2026-12-21）：
 *    - 由 CSettingPageBase + 6 个子类（QPainter/CWidget 实现）重构为 CSettingView（QML 实现）
 *    - 继承 CQmlWidget，渲染逻辑由 SettingView.qml 接管
 *    - CSettingModel 暴露页面行数据/当前值到 QML
 *    - 一个 CSettingView 实例对应一个页面类型，替代原来的 6 个子类
 *    - CSettingEditorPage 保持 QWidget 实现（复杂代码编辑器不迁移）
 */

#ifndef __TKC_UI_SETTING_CSETTINGVIEW_H__
#define __TKC_UI_SETTING_CSETTINGVIEW_H__

#include <Qml/BaseQml/CQmlWidget.h>

namespace tkc
{
    /// 设置页面类型
    enum ESettingPageType
    {
        SETTING_PAGE_GENERAL    = 0,  // 通用设置
        SETTING_PAGE_APPEARANCE = 1,  // 外观设置
        SETTING_PAGE_QUOTE      = 2,  // 行情设置
        SETTING_PAGE_TRADE      = 3,  // 交易设置
        SETTING_PAGE_SHORTCUT   = 4,  // 快捷键
        SETTING_PAGE_ABOUT      = 5,  // 关于
    };

    /************************************************************************/
    /* CSettingModel — 暴露设置页数据到 QML                                */
    /************************************************************************/
    class CSettingModel : public QObject
    {
        Q_OBJECT

        Q_PROPERTY(QString       pageTitle   READ pageTitle   NOTIFY pageChanged)
        Q_PROPERTY(QVariantList  rows        READ rows        NOTIFY pageChanged)
        Q_PROPERTY(bool          isAboutPage READ isAboutPage NOTIFY pageChanged)

    public:
        explicit CSettingModel(ESettingPageType ePage, QObject* pParent = nullptr);
        ~CSettingModel();

        // ── QML 属性 ──
        QString      pageTitle() const;
        QVariantList rows() const;
        bool         isAboutPage() const;

        // ── 外部接口 ──
        void setPageType(ESettingPageType ePage);
        ESettingPageType pageType() const { return m_ePage; }

        /// 应用暂存设置（Apply 按钮）
        void applySettings();
        /// 从 CUserSettings 重新加载暂存（切页时调用）
        void reloadStaging();

        // ── QML 可调用 ──
        /// QML 控件值变更回调
        Q_INVOKABLE void onRowValueChanged(int nRow, const QVariant& value);

    signals:
        void pageChanged();

    private:
        ESettingPageType    m_ePage;

        /// 行结构: type, label, value, options, controlId, min, max, suffix
        struct SRow
        {
            QString         qsType;         // "checkbox" / "combobox" / "spinbox" / "label"
            QString         qsLabel;
            QVariant        vValue;         // bool / int(index) / int(spinbox)
            QStringList     vOptions;       // combobox 选项
            r_int32         nControlId;     // 控件 ID
            r_int32         nMin;           // spinbox 最小值
            r_int32         nMax;           // spinbox 最大值
            QString         qsSuffix;       // spinbox 后缀
        };

        QList<SRow>         m_vRows;
        QString             m_qsTitle;

        void buildPage();
        void buildGeneralPage();
        void buildAppearancePage();
        void buildQuotePage();
        void buildTradePage();
        void buildShortcutPage();
        void buildAboutPage();
    };

    /************************************************************************/
    /* CSettingView — QML 设置页宿主控件                                    */
    /************************************************************************/
    class DLL_TRANS_SETTINGPANEL CSettingView : public tkb::CQmlWidget
    {
        Q_OBJECT

    public:
        explicit CSettingView(ESettingPageType ePage, QWidget* pParent = nullptr);
        virtual ~CSettingView();

        /// 应用暂存设置
        void applySettings();
        /// 从 CUserSettings 重新加载暂存
        void reloadStaging();

    protected:
        QUrl qmlSource() const override;
        void registerContext(QQmlContext* ctx) override;

    private:
        CSettingModel*      m_pSettingModel;
    };

} // namespace tkc

#endif // __TKC_UI_SETTING_CSETTINGVIEW_H__
