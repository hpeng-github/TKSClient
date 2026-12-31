/****************************************************************************
 *  @brief  ：图像类资源中心
 *  @author  hxp
 *  @date   : 2025.01.18
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARYS_UIRESOURCE_CIMAGECENTER_H__
#define __TKB_LIBRARYS_UIRESOURCE_CIMAGECENTER_H__

#include "CThemeDef.h"
#include <QIcon>

namespace tkb
{
    TK_CLS_PTR_DECL(CImageCenterPrivate);

    class CImageCenter
    {
        TK_CLS_IMPL_DECL(CImageCenterPrivate, CImageCenter);
    public:
        CImageCenter();
        virtual ~CImageCenter();

        QString getThemeButton(EThemeImage eImage);

        void initImages(const QString& qsRootDir);

        void setCurrentTheme(EThemeMode eThemeMode);

        const QIcon* getIcon(const QString& qsKey) const;
        const QIcon* getStandardIcon(QStyle::StandardPixmap pixmap, QWidget* pWidget, const QStyleOption* opt = nullptr, double dOpacity = 0.25) const;
        const QPixmap* getPixmap(const QString& qsKey) const;

        const QPixmap* getSvgPixmap(const QString& qsSvgPath, const QColor& color);

        // 渲染 SVG 到指定大小的 QPixmap（不着色，保留 SVG 原色）
        static QPixmap renderSvg(const QString& qsSvgPath, int nSize);

    private:
        QPixmap createTransparentPixmap(const QPixmap& pixmap, double dOpacity) const;

        QString getThemeSystemButton(EThemeImage eImage);
    };
}
#endif

