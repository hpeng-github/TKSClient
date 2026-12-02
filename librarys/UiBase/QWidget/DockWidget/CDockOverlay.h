#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CDOCKOVERLAY_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CDOCKOVERLAY_H__
/*******************************************************************************
** Qt Advanced Docking System
** Copyright (C) 2017 Uwe Kindler
**
** This library is free software; you can redistribute it and/or
** modify it under the terms of the GNU Lesser General Public
** License as published by the Free Software Foundation; either
** version 2.1 of the License, or (at your option) any later version.
**
** This library is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
** Lesser General Public License for more details.
**
** You should have received a copy of the GNU Lesser General Public
** License along with this library; If not, see <http://www.gnu.org/licenses/>.
******************************************************************************/

#include "CDockDef.h"
#include <QWidget/BaseWidget/CFrame.h>
#include <QWidget/BaseWidget/CWidget.h>

QT_FORWARD_DECLARE_CLASS(QGridLayout)

namespace tkb
{
    TK_CLS_PTR_DECL(CDockOverlayPrivate)
    TK_CLS_PTR_DECL(CDockOverlayCrossPrivate)

    class CDockOverlayCross;

    class DLL_TRANS_DOCKWIDGET CDockOverlay : public CFrame
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CDockOverlayPrivate, CFrame)

        friend class CDockOverlayCross;

    public:
        enum EMode
        {
            Overlay_DockArea,
            Overlay_Container
        };

        CDockOverlay(QWidget* parent, EMode eMode = Overlay_DockArea);
        virtual ~CDockOverlay();

        virtual bool event(QEvent* e) override;

        r_int32 tabIndexUnderCursor() const;

        bool dropPreviewEnabled() const;

        QRect dropOverlayRect() const;

        void setAllowedAreas(EDockAreaStates areas);
        void setAllowedArea(EDockAreaState area, bool bEnable);
        EDockAreaState showOverlay(QWidget* target);
        EDockAreaState dropAreaUnderCursor() const;
        EDockAreaState visibleDropAreaUnderCursor() const;
        EDockAreaStates allowedAreas() const;

        void hideOverlay();
        void enableDropPreview(bool bEnable);

    protected:
        virtual void showEvent(QShowEvent* e) override;
        virtual void hideEvent(QHideEvent* e) override;
        virtual void paintEvent(QPaintEvent* e) override;
    };


    /*!
     * DockOverlayCross shows a cross with 5 different drop area possibilities.
     * I could have handled everything inside m_pDockOverlay, but because of some
     * styling issues it's better to have a separate class for the cross.
     * You can style the cross icon using the property system.
     * \code
     * ads--CDockOverlayCross
      {
            qproperty-iconFrameColor: palette(highlight);
            qproperty-iconBackgroundColor: palette(base);
            qproperty-iconOverlayColor: palette(highlight);
            qproperty-iconArrowColor: rgb(227, 227, 227);
            qproperty-iconShadowColor: rgb(0, 0, 0);
        }
     * \endcode
     * Or you can use the iconColors property to pass in AARRGGBB values as
     * hex string like shown in the example below.
     * \code
     * ads--CDockOverlayCross
     * {
     *     qproperty-iconColors: "Frame=#ff3d3d3d Background=#ff929292 Overlay=#1f3d3d3d arrow=#ffb4b4b4 Shadow=#40474747";
     * }
     * \endcode
     */
    class DLL_TRANS_DOCKWIDGET CDockOverlayCross : public CWidget
    {
        Q_OBJECT
        Q_PROPERTY(QString iconColors READ iconColors WRITE setIconColors)
        Q_PROPERTY(QColor iconFrameColor READ iconColor WRITE setIconFrameColor)
        Q_PROPERTY(QColor iconBackgroundColor READ iconColor WRITE setIconBackgroundColor)
        Q_PROPERTY(QColor iconOverlayColor READ iconColor WRITE setIconOverlayColor)
        Q_PROPERTY(QColor iconArrowColor READ iconColor WRITE setIconArrowColor)
        Q_PROPERTY(QColor iconShadowColor READ iconColor WRITE setIconShadowColor)
        TK_CLS_IMPL_DECL(CDockOverlayCrossPrivate, CWidget)

        friend class CDockOverlay;

    public:
        enum EIconColor
        {
            Color_Frame,///< the color of the frame of the small window icon
            Color_WindowBackground,///< the background color of the small window in the icon
            Color_Overlay,///< the color that shows the pOverlay (the dock side) in the icon
            Color_Arrow,///< the arrow that points into the direction
            Color_Shadow///< the color of the shadow rectangle that is painted below the icons
        };

    public:
        CDockOverlayCross(CDockOverlay* pOverlay);
        virtual ~CDockOverlayCross();


        QColor iconColor(EIconColor eColorIndex) const;
        void setIconColor(EIconColor eColorIndex, const QColor& color);

        EDockAreaState cursorLocation() const;

        void reset();
        void updatePosition();
        void updateOverlayIcons();
        void setIconColors(const QString& qsColors);
        void setupOverlayCross(CDockOverlay::EMode eMode);

    protected:
        virtual void showEvent(QShowEvent* e) override;

        QString iconColors() const;

        QColor iconColor() const { return QColor(); }
        void setIconFrameColor(const QColor& color) { setIconColor(Color_Frame, color); }
        void setIconBackgroundColor(const QColor& color) { setIconColor(Color_WindowBackground, color); }
        void setIconOverlayColor(const QColor& color) { setIconColor(Color_Overlay, color); }
        void setIconArrowColor(const QColor& color) { setIconColor(Color_Arrow, color); }
        void setIconShadowColor(const QColor& color) { setIconColor(Color_Shadow, color); }

        void setAreaWidgets(const QHash<EDockAreaState, QWidget*>& widgets);
    }; // CDockOverlayCross

} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CDOCKOVERLAY_H__
