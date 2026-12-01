/**
  * 浮动窗口泊位
 **/

#ifndef __LKB_LIBRARY_CUSTOMWIDGET_CDOCKBERTH_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_CDOCKBERTH_H__

#include "CDockDef.h"
#include <QWidget/BaseWidget/CFrame.h>
#include <QWidget/BaseWidget/CWidget.h>

namespace LKB
{
    // 前项声明
    class CDockBerthCross;

    class DLL_TRANS_DOCKWIDGET CDockBerth : public CFrame
    {
        Q_OBJECT
    public:
        CDockBerth(CDockBerthMode eMode, QWidget* parent = NULL);
        virtual ~CDockBerth();

        bool previewEnabled() const;
        void setPreviewEnabled(bool bEnabled);

        QRect dropBerthRect() const;

        EDockAreaStates allowedAreaStates() const;
        void setAllowedAreaStates(EDockAreaStates eStates);

        EDockAreaState dockAreaStateUnderCursor() const;
        EDockAreaState visibleDropAreaStateUnderCursor() const;

        void hideBerth();
        EDockAreaState showBerth(QWidget* target);

    protected:
        virtual bool event(QEvent* e) override;
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void showEvent(QShowEvent* e) override;
        virtual void hideEvent(QHideEvent* e) override;

    protected:

        bool                                              m_bPreviewEnabled;

        QRect                                             m_rctArea;
        CDockBerthMode                                    m_eMode;
        EDockAreaState                                    m_eLastAreaState;
        EDockAreaStates                                   m_allowedStates;
        CDockBerthCross*                                  m_pCross;
        QPointer<QWidget>                                 m_targetWidget;
    };


    class CDockBerthCross : public CWidget
    {
        Q_OBJECT
    public:
        enum EBerthColor
        {
            FRAMECOLOR,            //< the color of the frame of the small window icon
            WINDOWBACKGROUNDCOLOR, //< the background color of the small window in the icon
            OVERLAYCOLOR,          //< the color that shows the overlay (the dock side) in the icon
            ARROWCOLOR,            //< the arrow that points into the direction
            SHADOWCOLOR            //< the color of the shadow rectangle that is painted below the icons
        };

    public:
        CDockBerthCross(CDockBerth* berth);
        virtual ~CDockBerthCross();

        EDockAreaState allowedAreaState() const;

        void reset();
        void updatePosition();
        void updateDockBerthIcons();
        void setupBerthCrossMode(CDockBerthMode eMode);
        void setBerthWidgets(const QHash<EDockAreaState, QWidget*>& widgets);
        void setIconColor(EBerthColor colorIndex, const QColor& color);

    protected:
        virtual void showEvent(QShowEvent* e) override;

        void updateDropIndicatorIcon(QWidget* pWidget);

        int berthAlignment(const EDockAreaState state);
        double dropIndicatiorWidth(QLabel* lb) const;
        QColor iconColor(EBerthColor colorIndex);
        QColor defaultIconColor(EBerthColor colorIndex);
        QPoint gridPosition(const EDockAreaState state);
        QWidget* createDropIndicatorWidget(EDockAreaState state, CDockBerthMode eMode);
        QPixmap createHighDpiDropIndicatorPixmap(const QSizeF& size, EDockAreaState state, CDockBerthMode eMode);

        bool                                            m_bUpdateRequired;
        double                                          m_dLastDevicePixelRatio;
        QColor                                          m_iconColors[5];
        CDockBerthMode                                  m_eMode;
        CDockBerth*                                     m_pParentBerth;
        QGridLayout*                                    m_pGridLayout;
        QHash<EDockAreaState, QWidget*>                 m_dropIndicatorWidgets;
    };

}
#endif