/**
 *  @brief  主题管理中心实现（原 CThemeManager 重命名）
 *  @author hxp
 *  @date   2025.01.18
 */

#include "CThemeManager.h"
#include "CFontCenter.h"
#include "CImageCenter.h"
#include "CColorCenter.h"
#include "CTextEngine.h"
#include "CMetricsCenter.h"
#include "CStyleSheetCenter.h"
#include <utils/Func/commonFunc.h>
#include <utils/Template/CAutoSingletonT.hpp>

IMPL_AUTOSINGLETONT(tkb::CThemeManager);

namespace tkb
{
    static const QColor s_invalidColor(Qt::white);
    static const QFont  s_invalidFont;

    /************************************************************************/
    /* class CThemeManager                                                  */
    /************************************************************************/
    CThemeManager::CThemeManager()
        : m_eThemeMode(MODE_ThemeDaytime)
        , m_ePriceColorScheme(EPriceColorSchemeCN)
        , m_pFontCenter(nullptr)
        , m_pImageCenter(nullptr)
        , m_pColorCenter(nullptr)
        , m_pTextEngine(nullptr)
        , m_pMetricsCenter(nullptr)
        , m_pStyleCenter(nullptr)
    {
    }

    CThemeManager::~CThemeManager()
    {
        tku::safeDeletePtr(m_pFontCenter);
        tku::safeDeletePtr(m_pImageCenter);
        tku::safeDeletePtr(m_pColorCenter);
        tku::safeDeletePtr(m_pTextEngine);
        tku::safeDeletePtr(m_pMetricsCenter);
        tku::safeDeletePtr(m_pStyleCenter);
    }

    void CThemeManager::init()
    {
        m_pFontCenter = new CFontCenter();
        m_pFontCenter->initFonts();
        m_pImageCenter = new CImageCenter();
        m_pColorCenter = new CColorCenter();
        m_pColorCenter->initColors();
        m_pStyleCenter = new CStyleSheetCenter();
        m_pTextEngine = new CTextEngine();
        m_pMetricsCenter = new CMetricsCenter();
    }

    // ========== 主题切换 ==========
    void CThemeManager::setCurrentTheme(EThemeMode eThemeMode)
    {
        if (eThemeMode == m_eThemeMode)
        {
            return;
        }

        EThemeMode oldTheme = m_eThemeMode;
        m_eThemeMode = eThemeMode;

        TK_CALLFUNC(m_pImageCenter, setCurrentTheme, eThemeMode);
        TK_CALLFUNC(m_pColorCenter, setCurrentTheme, eThemeMode);
        TK_CALLFUNC(m_pFontCenter, setCurrentTheme, eThemeMode);

        emit sigThemeChanged(oldTheme, m_eThemeMode);
    }

    EThemeMode CThemeManager::getCurrentTheme()
    {
        return m_eThemeMode;
    }

    // ========== 涨跌方案 ==========
    void CThemeManager::setPriceColorScheme(EPriceColorScheme eScheme)
    {
        if (eScheme == m_ePriceColorScheme)
        {
            return;
        }
        EPriceColorScheme oldScheme = m_ePriceColorScheme;
        m_ePriceColorScheme = eScheme;

        // 通知 CColorCenter 重设涨跌色（目前 CColorCenter 还没这个接口，后续补）
        TK_CALLFUNC(m_pColorCenter, setPriceColorScheme, eScheme);

        emit sigPriceColorSchemeChanged(oldScheme, eScheme);
    }

    // ========== Source Root Dir ==========
    void CThemeManager::setSourceRootDir(const QString& qsDir)
    {
        m_qsRootDir = qsDir;
        TK_CALLFUNC(m_pStyleCenter, setRootDir, qsDir);
    }

    // ========== 图片 ==========
    const QIcon* CThemeManager::getIcon(const QString& qsKey) const
    {
        return TK_GETFUNC(m_pImageCenter, getIcon, nullptr, qsKey);
    }

    const QIcon* CThemeManager::getStandardIcon(QStyle::StandardPixmap pixmap, QWidget* pWidget, const QStyleOption* opt /*= nullptr*/, double dOpacity /*= 0.25*/) const
    {
        return TK_GETFUNC(m_pImageCenter, getStandardIcon, nullptr, pixmap, pWidget, opt, dOpacity);
    }

    const QPixmap* CThemeManager::getPixmap(const QString& qsKey) const
    {
        return TK_GETFUNC(m_pImageCenter, getPixmap, nullptr, qsKey);
    }

    const QPixmap* CThemeManager::getSvgPixmap(const QString& qsSvgPath, EThemeColor eColor) const
    {
        if (nullptr == m_pImageCenter)
            return nullptr;
        const QColor& color = getColorRef(eColor);
        return m_pImageCenter->getSvgPixmap(qsSvgPath, color);
    }

    const QPixmap* CThemeManager::getSvgPixmap(const QString& qsSvgPath, const QColor& color) const
    {
        if (nullptr == m_pImageCenter)
            return nullptr;
        return m_pImageCenter->getSvgPixmap(qsSvgPath, color);
    }

    QPixmap CThemeManager::renderSvg(const QString& qsSvgPath, int nSize) const
    {
        return CImageCenter::renderSvg(qsSvgPath, nSize);
    }

    const QString CThemeManager::getImageName(EThemeImage eImage) const
    {
        return TK_GETFUNC(m_pImageCenter, getThemeButton, "", eImage);
    }

    // ========== 颜色 ==========
    const QColor* CThemeManager::getColor(EThemeColor eThemeColor) const
    {
        return TK_GETFUNC(m_pColorCenter, getColor, nullptr, eThemeColor);
    }

    const QColor& CThemeManager::getColorRef(EThemeColor eThemeColor) const
    {
        return TK_GETFUNC(m_pColorCenter, getColorRef, s_invalidColor, eThemeColor);
    }

    const QColor* CThemeManager::getCstColor(EThemeColor eThemeColor) const
    {
        return TK_GETFUNC(m_pColorCenter, getCstColor, nullptr, eThemeColor);
    }

    tkb::EThemeColor CThemeManager::getColor2Cst(EThemeColor eThemeColor) const
    {
        return TK_GETFUNC(m_pColorCenter, getColor2Cst, CLR_NONE, eThemeColor);
    }

    // ========== 字体 ==========
    const QFont* CThemeManager::getFont(EThemeFont eThemeFont) const
    {
        return TK_GETFUNC(m_pFontCenter, getFont, nullptr, eThemeFont);
    }

    const QFont& CThemeManager::getFontRef(EThemeFont eThemeFont) const
    {
        return TK_GETFUNC(m_pFontCenter, getFontRef, s_invalidFont, eThemeFont);
    }

    // ========== 文本 ==========
    void CThemeManager::initPostfix(const QFont& fnt)
    {
        TK_CALLFUNC(m_pTextEngine, initPostfix, fnt);
    }

    const r_uint64 CThemeManager::getFontHash(const QFont& fnt)
    {
        return TK_GETFUNC(m_pTextEngine, getFontHash, 0, fnt);
    }

    const QVector<QStaticTextQtr>& CThemeManager::getPostFix() const
    {
        return TK_GETFUNC(m_pTextEngine, getPostFix, QVector<QStaticTextQtr>());
    }

    QStaticTextQtr CThemeManager::getStaticText(const QString& qsText, const QFont& fnt)
    {
        return TK_GETFUNC(m_pTextEngine, getStaticText, nullptr, qsText, fnt);
    }

    void CThemeManager::getStaticTexts(const QString& qsText, const QFont& fnt, QVector<QStaticTextQtr>& vTexts)
    {
        TK_CALLFUNC(m_pTextEngine, getStaticTexts, qsText, fnt, vTexts);
    }

    void CThemeManager::getStaticTexts(const QString& qsText, r_uint64 fntHash, const QFont& fnt, QVector<QStaticTextQtr>& vTexts)
    {
        TK_CALLFUNC(m_pTextEngine, getStaticTexts, qsText, fntHash, fnt, vTexts);
    }

    // ========== 度量 ==========
    const r_int32 CThemeManager::getMetric(EThemeMetrics metric) const
    {
        return TK_GETFUNC(m_pMetricsCenter, getMetric, 0, metric);
    }

    const QSize& CThemeManager::getMetrics(EThemeMetrics metric) const
    {
        return TK_GETFUNC(m_pMetricsCenter, getMetrics, QSize(0, 0), metric);
    }

    // ========== 样式表 ==========
    QString CThemeManager::getStyleSheet(r_int32 nStyle) const
    {
        if (m_pStyleCenter)
        {
            return m_pStyleCenter->getStyleSheet((CStyleSheetCenter::EStyleSheet)nStyle);
        }
        return "";
    }

    QString CThemeManager::getMainQss() const
    {
        if (m_pStyleCenter)
        {
            return m_pStyleCenter->getMainQss();
        }
        return "";
    }

}
