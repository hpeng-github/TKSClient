/**
 *  @brief  主题管理中心（原 CThemeManager 重命名）
 *  @author hxp
 *  @date   2025.01.18
 *  @notices：
 *     - 2026-11-11 重命名为 CThemeManager，补齐总控职责：
 *       全局 QSS 加载 + Token 替换 + 涨跌方案切换
 */

#ifndef __TKB_LIBRARYS_UIRESOURCE_CTHEMEMANAGER_H__
#define __TKB_LIBRARYS_UIRESOURCE_CTHEMEMANAGER_H__

#include "CThemeDef.h"
#include "IUiResourceHandler.h"
#include <utils/Template/CAutoSingletonT.h>

namespace tkb
{
    // 前项声明
    class CFontCenter;
    class CImageCenter;
    class CColorCenter;
    class CTextEngine;
    class CMetricsCenter;
    class CStyleSheetCenter;

    /**
     * @brief 主题管理总控单例
     *
     * 持有 ColorCenter / FontCenter / ImageCenter / StyleSheetCenter 等子中心，
     * 对外提供统一的主题切换、颜色/字体/样式表获取接口。
     *
     * 便捷访问宏（TK_COLOR / TK_FONT / TK_THEME ...）定义在文件末尾。
     */
    class DLL_TRANS_UIRESOURCE CThemeManager : public QObject, public tku::CAutoSingletonT<CThemeManager>
    {
        Q_OBJECT

    public:
        CThemeManager();
        virtual ~CThemeManager();

        void init();

        // common
        void setSourceRootDir(const QString& qsDir);

        // ========== 主题 ==========
        EThemeMode getCurrentTheme();
        void setCurrentTheme(EThemeMode eThemeMode);

        /** 涨跌颜色方案：A股红涨绿跌 / 美股绿涨红跌 */
        enum EPriceColorScheme
        {
            EPriceColorSchemeCN = 0,  // A股：红涨绿跌
            EPriceColorSchemeUS = 1,  // 美股：绿涨红跌
        };
        void setPriceColorScheme(EPriceColorScheme eScheme);
        EPriceColorScheme getPriceColorScheme() const { return m_ePriceColorScheme; }

        // ========== 图片 ==========
        const QIcon* getIcon(const QString& qsKey) const;
        const QIcon* getStandardIcon(QStyle::StandardPixmap pixmap, QWidget* pWidget, const QStyleOption* opt = nullptr, double dOpacity = 0.25) const;
        const QPixmap* getPixmap(const QString& qsKey) const;
        const QPixmap* getSvgPixmap(const QString& qsSvgPath, EThemeColor eColor = CLR_TXT_Normal) const;
        const QPixmap* getSvgPixmap(const QString& qsSvgPath, const QColor& color) const;
        // 渲染 SVG 到指定大小 QPixmap（不着色，保留原色），用于多彩 Logo 等场景
        QPixmap renderSvg(const QString& qsSvgPath, int nSize) const;
        const QString getImageName(EThemeImage eImage) const;

        // ========== 颜色 ==========
        const QColor* getColor(EThemeColor eThemeColor) const;
        const QColor& getColorRef(EThemeColor eThemeColor) const;
        const QColor* getCstColor(EThemeColor eThemeColor) const;
        tkb::EThemeColor getColor2Cst(EThemeColor eThemeColor) const;

        // ========== 字体 ==========
        const QFont* getFont(EThemeFont eThemeFont) const;
        const QFont& getFontRef(EThemeFont eThemeFont) const;

        // ========== 文本 ==========
        void initPostfix(const QFont& fnt);
        const r_uint64 getFontHash(const QFont& fnt);
        const QVector<QStaticTextQtr>& getPostFix() const;
        QStaticTextQtr getStaticText(const QString& qsText, const QFont& fnt);
        void getStaticTexts(const QString& qsText, const QFont& fnt, QVector<QStaticTextQtr>& vTexts);
        void getStaticTexts(const QString& qsText, r_uint64 fntHash, const QFont& fnt, QVector<QStaticTextQtr>& vTexts);

        // ========== 度量 ==========
        const r_int32 getMetric(EThemeMetrics metric) const;
        const QSize& getMetrics(EThemeMetrics metric) const;

        // ========== 样式表 ==========
        QString getStyleSheet(r_int32 nStyle) const;

        /**
         * @brief 加载全局 main.qss，处理 @import，替换 {{CLR_xxx}} 等 Token，
         *        返回可直接 qApp->setStyleSheet() 的完整 QSS 字符串
         */
        QString getMainQss() const;

    signals:
        void sigThemeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd);
        void sigPriceColorSchemeChanged(tkb::CThemeManager::EPriceColorScheme oldScheme,
                                        tkb::CThemeManager::EPriceColorScheme newScheme);

    protected:
        QString                                 m_qsRootDir;

        EThemeMode                              m_eThemeMode;
        EPriceColorScheme                       m_ePriceColorScheme;
        CFontCenter*                            m_pFontCenter;
        CImageCenter*                           m_pImageCenter;
        CColorCenter*                           m_pColorCenter;
        CTextEngine*                            m_pTextEngine;
        CMetricsCenter*                         m_pMetricsCenter;
        CStyleSheetCenter*                      m_pStyleCenter;
    };
}

// ========== 便捷访问宏（统一 TK_ 前缀 + UPPER_CASE） ==========
// 用法：TK_COLOR(CLR_Nav_Base)  →  返回 QColor*
//       TK_CLR(CLR_Nav_Base)    →  返回 const QColor& (无需解引用)
//       TK_FONT(FNT_Normal)     →  返回 QFont*
//       TK_FNT(FNT_Normal)      →  返回 const QFont& (无需解引用)
// 注意：参数可以是枚举常量或变量，宏不加 tkb:: 前缀。
//       在非 tkb 命名空间中使用时，需在 .cpp 文件内加 using namespace tkb;
#define TK_ICON(...)                            tkb::CThemeManager::instance()->getIcon(__VA_ARGS__)
#define TK_PIXMAP(...)                          tkb::CThemeManager::instance()->getPixmap(__VA_ARGS__)
#define TK_SVG_PIXMAP(path, ...)                tkb::CThemeManager::instance()->getSvgPixmap(path, ##__VA_ARGS__)
#define TK_IMAGENAME(...)                       tkb::CThemeManager::instance()->getImageName(__VA_ARGS__)
#define TK_COLOR(...)                           tkb::CThemeManager::instance()->getColor(__VA_ARGS__)
#define TK_CLR(...)                             tkb::CThemeManager::instance()->getColorRef(__VA_ARGS__)
#define TK_COLOR_CST(...)                       tkb::CThemeManager::instance()->getCstColor(__VA_ARGS__)   // 对比色
#define TK_CLR_2_CST(...)                       tkb::CThemeManager::instance()->getColor2Cst(__VA_ARGS__)
#define TK_FONT(...)                            tkb::CThemeManager::instance()->getFont(__VA_ARGS__)
#define TK_FNT(...)                             tkb::CThemeManager::instance()->getFontRef(__VA_ARGS__)
#define TK_STYLESHEET(...)                      tkb::CThemeManager::instance()->getStyleSheet(__VA_ARGS__)
#define TK_THEME()                              tkb::CThemeManager::instance()->getCurrentTheme()
#define TK_MAIN_QSS()                           tkb::CThemeManager::instance()->getMainQss()
#define TK_POSTFIX()                            tkb::CThemeManager::instance()->getPostFix()
#define TK_FONTHASH(...)                        tkb::CThemeManager::instance()->getFontHash(__VA_ARGS__)
#define TK_STATICTEXT(...)                      tkb::CThemeManager::instance()->getStaticText(__VA_ARGS__)
#define TK_STATICTEXTS(...)                     tkb::CThemeManager::instance()->getStaticTexts(__VA_ARGS__)
#define TK_METRIC(...)                          tkb::CThemeManager::instance()->getMetric(__VA_ARGS__)
#define TK_METRICS(...)                         tkb::CThemeManager::instance()->getMetrics(__VA_ARGS__)

#endif // __TKB_LIBRARYS_UIRESOURCE_CTHEMEMANAGER_H__
