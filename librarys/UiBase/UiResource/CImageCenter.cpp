#include "CImageCenter.h"
#include <QSvgRenderer>
#include <QPainter>
#include <QRegularExpression>
#include <QFile>

#define ERROR_IMAGE ":/image/image/svg/tk_img_error.svg"

namespace tkb
{
    /************************************************************************/
    /* class CImageCenterPrivate                                            */
    /************************************************************************/
    class CImageCenterPrivate
    {
    public:
        CImageCenterPrivate(CImageCenter* _this)
            : impl(_this)
            , m_eThemeMode(MODE_ThemeDaytime)
        {

        }

        CImageCenter*                       impl;
        EThemeMode                          m_eThemeMode;
        QIcon                               m_defaultIcon;
        QPixmap                             m_defaultPixmap;
        tku::RWMutex                        m_mutex;
        QMap<QString, QPixmap>              m_pixmaps;
    };

    /************************************************************************/
    /* class CImageCenter                                                   */
    /************************************************************************/
    CImageCenter::CImageCenter()
    {
        impl = boost::make_shared<CImageCenterPrivate>(this);
    }

    CImageCenter::~CImageCenter()
    {

    }

    void CImageCenter::initImages(const QString& qsRootDir)
    {
        impl->m_defaultPixmap = QPixmap(0, 0);                                                                                                                                                                                                                 
        impl->m_defaultPixmap.fill(QColor(0, 0, 0, 0));
        impl->m_defaultIcon.addPixmap(impl->m_defaultPixmap);

        const QString& qsImageDir = qsRootDir + QDir::separator() + "image/";
        QFileInfo info(qsImageDir);
        /*if (info.isDir())
        {
            QDir dr(qsPath);
            QFileInfoList infoLists = dr.entryInfoList(QDir::Files | QDir::NoDotAndDotDot | QDir::Dirs);
            for (const QFileInfo& subInfo : infoLists)
            {
                if (subInfo.isDir())
                {
                    parser(eStyle, subInfo.absoluteFilePath());
                }
                else
                {
                    doParserFile(eStyle, subInfo);
                }
            }
        }
        else
        {
            doParserFile(eStyle, info);
        }*/
    }

    void CImageCenter::setCurrentTheme(EThemeMode eThemeMode)
    {
        impl->m_eThemeMode = eThemeMode;
    }

    /*void CImageCenter::parser(EImageStyle eStyle, const QString& qsPath)
    {
        QFileInfo info(qsPath);
        if (info.isDir())
        {
            QDir dr(qsPath);
            QFileInfoList infoLists = dr.entryInfoList(QDir::Files | QDir::NoDotAndDotDot | QDir::Dirs);
            for(const QFileInfo& subInfo : infoLists)
            {
                if (subInfo.isDir())
                {
                    parser(eStyle, subInfo.absoluteFilePath());
                }
                else
                {
                    doParserFile(eStyle, subInfo);
                }
            }
        }
        else
        {
            doParserFile(eStyle, info);
        }
    }

    void CImageCenter::doParserFile(EImageStyle eStyle, const QFileInfo& info)
    {
        if (info.isFile())
        {
            const QString& qsSuffix = info.suffix().toLower();
            if ("jpg" == qsSuffix || "png" == qsSuffix
                || "jpeg" == qsSuffix || "bmp" == qsSuffix)
            {
                QFile file(info.absoluteFilePath());
                if (!file.open(QIODevice::ReadOnly))
                {
                    return;
                }

                QPixmap pixMap;
                pixMap.loadFromData(file.readAll());
                m_allPixmapMap[info.baseName()][eStyle] = pixMap;

                QIcon icon;
                icon.addPixmap(pixMap);
                m_allIconMap[info.baseName()][eStyle] = icon;
            }
        }
    }*/

    QPixmap CImageCenter::createTransparentPixmap(const QPixmap& pixmap, double dOpacity) const
    {
        QPixmap TransparentPixmap(pixmap.size());
        TransparentPixmap.fill(Qt::transparent);
        QPainter p(&TransparentPixmap);
        p.setOpacity(dOpacity);
        p.drawPixmap(0, 0, pixmap);
        return TransparentPixmap;
    }

    const QIcon* CImageCenter::getIcon(const QString& qsKey) const
    {
        //QMap<QString, QMap<EImageStyle, QIcon> >::const_iterator fIter = m_allIconMap.find(qsKey);
        //if (m_allIconMap.end() != fIter)
        //{
        //    // 优先从当前的风格中查找
        //    QMap<EImageStyle, QIcon>::const_iterator sIter = fIter.value().find(m_eCurrentStyle);
        //    if (fIter.value().end() != sIter)
        //    {
        //        return &(*sIter);
        //    }

        //    // 当前风格找不到则从全局中查找
        //    sIter = fIter.value().find(STYLE_GLOBAL);
        //    if (fIter.value().end() != sIter)
        //    {
        //        return &(*sIter);
        //    }
        //}
        return &impl->m_defaultIcon;
    }

    const QIcon* CImageCenter::getStandardIcon(QStyle::StandardPixmap pixmap, QWidget* pWidget, const QStyleOption* opt/* = nullptr*/, double dOpacity/* = 0.25*/) const
    {
        if (nullptr == pWidget || nullptr == pWidget->style())
        {
            return &impl->m_defaultIcon;
        }

        QIcon icon;
        QPixmap qPixmap = pWidget->style()->standardPixmap(pixmap, opt, pWidget);
        icon.addPixmap(createTransparentPixmap(qPixmap, dOpacity), QIcon::Disabled);
        icon.addPixmap(qPixmap, QIcon::Normal);
        return &icon;
    }

    const QPixmap* CImageCenter::getPixmap(const QString& qsKey) const
    {
        {
            tku::ReadLock lk(impl->m_mutex);
            QMap<QString, QPixmap>::iterator iter = impl->m_pixmaps.find(qsKey);
            if (impl->m_pixmaps.end() != iter)
            {
                return &iter.value();
            }
        }

        // 从qrc文件加载图片
        QPixmap pixmap(qsKey);
        if (!pixmap.isNull())
        {
            tku::WriteLock lk(impl->m_mutex);
            QMap<QString, QPixmap>::iterator iter = impl->m_pixmaps.insert(impl->m_pixmaps.end(), qsKey, pixmap);
            return &iter.value();
        }

        // QPixmap 无法加载 SVG（缺少 qsvg.dll 插件时），用 QSvgRenderer 渲染
        if (qsKey.endsWith(".svg", Qt::CaseInsensitive))
        {
            QSvgRenderer renderer(qsKey);
            if (renderer.isValid())
            {
                QPixmap svgPixmap(renderer.defaultSize());
                svgPixmap.fill(Qt::transparent);
                QPainter painter(&svgPixmap);
                renderer.render(&painter);
                painter.end();

                tku::WriteLock lk(impl->m_mutex);
                QMap<QString, QPixmap>::iterator iter = impl->m_pixmaps.insert(impl->m_pixmaps.end(), qsKey, svgPixmap);
                return &iter.value();
            }
        }

        return &impl->m_defaultPixmap;
    }

    const QPixmap* CImageCenter::getSvgPixmap(const QString& qsSvgPath, const QColor& color)
    {
        QString qsColorHex = color.name(QColor::HexRgb);
        QString qsCacheKey = qsSvgPath + "|" + qsColorHex;

        // 缓存命中
        {
            tku::ReadLock lk(impl->m_mutex);
            auto iter = impl->m_pixmaps.find(qsCacheKey);
            if (iter != impl->m_pixmaps.end())
                return &iter.value();
        }

        // 读 SVG
        QFile file(qsSvgPath);
        if (!file.open(QIODevice::ReadOnly))
            return &impl->m_defaultPixmap;

        QString svgContent = QString::fromUtf8(file.readAll());
        file.close();

        // 替换 fill 颜色
        static QRegularExpression fillRegex("fill=\"[^\"]*\"");
        if (svgContent.contains(fillRegex))
            svgContent.replace(fillRegex, QString("fill=\"%1\"").arg(qsColorHex));
        else
            svgContent.replace("<path", QString("<path fill=\"%1\"").arg(qsColorHex), Qt::CaseSensitive);

        // 渲染
        QSvgRenderer renderer(svgContent.toUtf8());
        if (!renderer.isValid())
            return &impl->m_defaultPixmap;

        QPixmap pixmap(renderer.defaultSize());
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        renderer.render(&painter);
        painter.end();

        tku::WriteLock lk(impl->m_mutex);
        auto iter = impl->m_pixmaps.insert(impl->m_pixmaps.end(), qsCacheKey, pixmap);
        return &iter.value();
    }

    QPixmap CImageCenter::renderSvg(const QString& qsSvgPath, int nSize)
    {
        QSvgRenderer renderer(qsSvgPath);
        if (!renderer.isValid())
            return QPixmap();
        QPixmap pixmap(nSize, nSize);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        renderer.render(&painter);
        painter.end();
        return pixmap;
    }

    QString CImageCenter::getThemeButton(EThemeImage eImage)
    {
        r_int32 nBtnKind = eImage / s_nKindCount;
        switch (nBtnKind)
        {
        case IMG_KindSystem: return getThemeSystemButton(eImage);
        default: return ERROR_IMAGE;
        }
    }

    QString CImageCenter::getThemeSystemButton(EThemeImage eImage)
    {
        switch (eImage)
        {
        // 主题切换图标：日间显示月亮，夜间显示太阳（不同图标，非颜色差异）
        case IMG_SystemThemeChange:
            return (impl->m_eThemeMode == MODE_ThemeDaytime)
                ? ":/btn_system/image/svg/System/tk_img_system_theme_nighttime.svg"
                : ":/btn_system/image/svg/System/tk_img_system_theme_daytime.svg";

        case IMG_SystemMinimize:    return ":/btn_system/image/svg/System/tk_img_system_minimize.svg";
        case IMG_SystemRestore:     return ":/btn_system/image/svg/System/tk_img_system_restore.svg";
        case IMG_SystemMaximize:    return ":/btn_system/image/svg/System/tk_img_system_maximize.svg";
        case IMG_SystemClose:       return ":/btn_system/image/svg/System/tk_img_system_close.svg";
        case IMG_SystemMainMenuQuote:    return ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_quote.svg";
        case IMG_SystemMainMenuTrade:    return ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_trade.svg";
        case IMG_SystemMainMenuHome:     return ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_home.svg";
        case IMG_SystemMainMenuStrategy: return ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_strategy.svg";
        case IMG_SystemMainMenuTools:    return ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_tool.svg";
        case IMG_SystemMainMenuSetting:  return ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_setting.svg";
        case IMG_QuotePackUp:   return ":/btn_quote/image/svg/Quote/tk_img_quote_packup.svg";
        case IMG_QuoteUnfold:   return ":/btn_quote/image/svg/Quote/tk_img_quote_unfold.svg";
        default: return ERROR_IMAGE;
        }
    }

}