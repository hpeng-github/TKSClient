#include "CDockOverlay.h"

#include "CDockArea.h"
#include "CDockTitleBar.h"
#include "IDockPanel.h"
#include "CAutoHideSideBar.h"
#include "IDockManager.h"
#include "CDockTabBar.h"

#include <iostream>
#include <QtWidgets/qlabel.h>

namespace tkb
{
    static const r_int32 InvalidTabIndex = -2;
    static const r_int32 AutoHideAreaWidth = 32;
    static const r_int32 AutoHideAreaMouseZone = 8;

    /************************************************************************/
    /* class CDockOverlayPrivate                                            */
    /************************************************************************/
    class CDockOverlayPrivate
    {
    public:
        CDockOverlayPrivate(CDockOverlay* _this)
            : impl(_this)
            , m_pCross(nullptr)
            , m_nTabIndex(InvalidTabIndex)
            , m_bDropPreviewEnabled(true)
            , m_eMode(CDockOverlay::Overlay_DockArea)
            , m_allowedAreas(Area_Default)
            , m_lastLocation(Area_Default)
        {

        }

        r_int32 sideBarOverlaySize(ESideBarLocation loaction)
        {
            IDockPanel* pPanel = qobject_cast<IDockPanel*>(m_pTargetWidget.data());
            CAutoHideSideBar* pSideBar = pPanel->autoHideSideBar(loaction);
            if (!pSideBar || !pSideBar->isVisibleTo(pPanel))
            {
                return AutoHideAreaWidth;
            }
            else
            {
                return (pSideBar->orientation() == Qt::Horizontal) ? pSideBar->height() : pSideBar->width();
            }
        }

        r_int32 sideBarMouseZone(ESideBarLocation loaction)
        {
            IDockPanel* pPanel = qobject_cast<IDockPanel*>(m_pTargetWidget.data());
            CAutoHideSideBar* pSideBar = pPanel->autoHideSideBar(loaction);
            if (!pSideBar || !pSideBar->isVisibleTo(pPanel))
            {
                return AutoHideAreaMouseZone;
            }
            else
            {
                return (pSideBar->orientation() == Qt::Horizontal) ? pSideBar->height() : pSideBar->width();
            }
        }

        CDockOverlay*                                impl;
        r_int32                                          m_nTabIndex;
        bool                                         m_bDropPreviewEnabled;
        QRect                                        m_dropAreaRect;
        CDockOverlayCross*                           m_pCross;
        QPointer<QWidget>                            m_pTargetWidget;
        EDockAreaStates                              m_allowedAreas;
        EDockAreaState                               m_lastLocation;
        CDockOverlay::EMode                          m_eMode;
    };


    /************************************************************************/
    /* class CDockOverlayCrossPrivate                                       */
    /************************************************************************/
    class CDockOverlayCrossPrivate
    {
    public:
        CDockOverlayCrossPrivate(CDockOverlayCross* _this)
            : impl(_this)
            , m_pGridLayout(nullptr)
            , m_pDockOverlay(nullptr)
            , m_bUpdateRequired(false)
            , m_dLastDevicePixelRatio(0.1)
            , m_eMode(CDockOverlay::Overlay_DockArea)
        {

        }

        CDockOverlayCross*                     impl;
        bool                                   m_bUpdateRequired;
        double                                 m_dLastDevicePixelRatio;
        CDockOverlay::EMode                    m_eMode;
        QGridLayout*                           m_pGridLayout;
        CDockOverlay*                          m_pDockOverlay;
        QHash<EDockAreaState, QWidget*>        m_dropIndicatorWidgets;
        QColor                                 m_iconColors[5];

        QPoint areaGridPosition(const EDockAreaState area)
        {
            if (CDockOverlay::Overlay_DockArea == m_eMode)
            {
                switch (area)
                {
                case Area_Top: return QPoint(1, 2);
                case Area_Right: return QPoint(2, 3);
                case Area_Bottom: return QPoint(3, 2);
                case Area_Left: return QPoint(2, 1);
                case Area_Center: return QPoint(2, 2);
                default: return QPoint();
                }
            }
            else
            {
                switch (area)
                {
                case Area_Top: return QPoint(0, 2);
                case Area_Right: return QPoint(2, 4);
                case Area_Bottom: return QPoint(4, 2);
                case Area_Left: return QPoint(2, 0);
                case Area_Center: return QPoint(2, 2);
                default: return QPoint();
                }
            }
        }

        QColor defaultIconColor(CDockOverlayCross::EIconColor eColorIndex)
        {
            QPalette pal = impl->palette();
            switch (eColorIndex)
            {
            case CDockOverlayCross::Color_Frame: return pal.color(QPalette::Active, QPalette::Highlight);
            case CDockOverlayCross::Color_WindowBackground: return pal.color(QPalette::Active, QPalette::Base);
            case CDockOverlayCross::Color_Overlay:
                {
                    QColor color = pal.color(QPalette::Active, QPalette::Highlight);
                    color.setAlpha(64);
                    return color;
                }
                break;

            case CDockOverlayCross::Color_Arrow: return pal.color(QPalette::Active, QPalette::Base);
            case CDockOverlayCross::Color_Shadow: return QColor(0, 0, 0, 64);
            default:
                return QColor();
            }

            return QColor();
        }

        QColor iconColor(CDockOverlayCross::EIconColor eColorIndex)
        {
            QColor color = m_iconColors[eColorIndex];
            if (!color.isValid())
            {
                color = defaultIconColor(eColorIndex);
                m_iconColors[eColorIndex] = color;
            }
            return color;
        }

        qreal dropIndicatiorWidth(QLabel* label) const
        {
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
            Q_UNUSED(llabel)
                return 40;
#else
            return static_cast<qreal>(label->fontMetrics().height()) * 3.f;
#endif
        }

        QWidget* createDropIndicatorWidget(EDockAreaState area, CDockOverlay::EMode eMode)
        {
            QLabel* label = new QLabel();
            label->setObjectName("DockWidgetAreaLabel");

            qreal metric = dropIndicatiorWidth(label);
            QSizeF size(metric, metric);
            if (isSideBarArea(area))
            {
                ESideBarLocation location = toSideBarLocation(area);
                if (isHorizontalSideBarLocation(location))
                {
                    size.setHeight(size.height() / 2);
                }
                else
                {
                    size.setWidth(size.width() / 2);
                }
            }

            label->setPixmap(createHighDpiDropIndicatorPixmap(size, area, eMode));
            label->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
            label->setAttribute(Qt::WA_TranslucentBackground);
            label->setProperty("dockWidgetArea", area);
            return label;
        }

        void updateDropIndicatorIcon(QWidget* pDropIndicatorWidget)
        {
            QLabel* label = qobject_cast<QLabel*>(pDropIndicatorWidget);
            const qreal metric = dropIndicatiorWidth(label);
            const QSizeF size(metric, metric);

            r_int32 nArea = label->property("dockWidgetArea").toInt();
            label->setPixmap(createHighDpiDropIndicatorPixmap(size, (EDockAreaState)nArea, m_eMode));
        }

        QPixmap createHighDpiDropIndicatorPixmap(const QSizeF& size, EDockAreaState area, CDockOverlay::EMode eMode)
        {
            QColor borderColor = iconColor(CDockOverlayCross::Color_Frame);
            QColor backgroundColor = iconColor(CDockOverlayCross::Color_WindowBackground);
            QColor overlayColor = iconColor(CDockOverlayCross::Color_Overlay);
            if (overlayColor.alpha() == 255)
            {
                overlayColor.setAlpha(64);
            }

#if QT_VERSION >= 0x050600
            double dDevicePixelRatio = impl->window()->devicePixelRatioF();
#else
            double dDevicePixelRatio = impl->window()->devicePixelRatio();
#endif
            QSizeF pixmapSize = size * dDevicePixelRatio;
            QPixmap pm(pixmapSize.toSize());
            pm.fill(QColor(0, 0, 0, 0));

            QPainter p(&pm);
            QPen pen = p.pen();
            QRectF shadowRect(pm.rect());
            QRectF baseRect;
            baseRect.setSize(shadowRect.size() * 0.7);
            baseRect.moveCenter(shadowRect.center());

            // Fill
            QColor shadowColor = iconColor(CDockOverlayCross::Color_Shadow);
            if (shadowColor.alpha() == 255)
            {
                shadowColor.setAlpha(64);
            }
            p.fillRect(shadowRect, shadowColor);

            // Drop area rect.
            p.save();
            QRectF areaRect;
            QLineF areaLine;
            QRectF nonAreaRect;
            switch (area)
            {
            case Area_Top:
                areaRect = QRectF(baseRect.x(), baseRect.y(), baseRect.width(), baseRect.height() * .5f);
                nonAreaRect = QRectF(baseRect.x(), shadowRect.height() * .5f, baseRect.width(), baseRect.height() * .5f);
                areaLine = QLineF(areaRect.bottomLeft(), areaRect.bottomRight());
                break;
            case Area_Right:
                areaRect = QRectF(shadowRect.width() * .5f, baseRect.y(), baseRect.width() * .5f, baseRect.height());
                nonAreaRect = QRectF(baseRect.x(), baseRect.y(), baseRect.width() * .5f, baseRect.height());
                areaLine = QLineF(areaRect.topLeft(), areaRect.bottomLeft());
                break;
            case Area_Bottom:
                areaRect = QRectF(baseRect.x(), shadowRect.height() * .5f, baseRect.width(), baseRect.height() * .5f);
                nonAreaRect = QRectF(baseRect.x(), baseRect.y(), baseRect.width(), baseRect.height() * .5f);
                areaLine = QLineF(areaRect.topLeft(), areaRect.topRight());
                break;
            case Area_Left:
                areaRect = QRectF(baseRect.x(), baseRect.y(), baseRect.width() * .5f, baseRect.height());
                nonAreaRect = QRectF(shadowRect.width() * .5f, baseRect.y(), baseRect.width() * .5f, baseRect.height());
                areaLine = QLineF(areaRect.topRight(), areaRect.bottomRight());
                break;
            default:
                break;
            }

            QSizeF baseSize = baseRect.size();
            bool bOuterContainerArea = (CDockOverlay::Overlay_Container == eMode)
                && (area != Area_Center)
                && !isSideBarArea(area);

            if (bOuterContainerArea)
            {
                baseRect = areaRect;
            }

            p.fillRect(baseRect, backgroundColor);

            if (areaRect.isValid())
            {
                pen = p.pen();
                pen.setColor(borderColor);
                p.setBrush(overlayColor);
                p.setPen(Qt::NoPen);
                p.drawRect(areaRect);

                pen = p.pen();
                pen.setWidth(1);
                pen.setColor(borderColor);
                pen.setStyle(Qt::DashLine);
                p.setPen(pen);
                p.drawLine(areaLine);
            }
            p.restore();


            p.save();
            // Draw outer border
            pen = p.pen();
            pen.setColor(borderColor);
            pen.setWidth(1);
            p.setBrush(Qt::NoBrush);
            p.setPen(pen);
            p.drawRect(baseRect);

            // draw window title bar
            p.setBrush(borderColor);
            QRectF FrameRect(baseRect.topLeft(), QSizeF(baseRect.width(), baseSize.height() / 10));
            p.drawRect(FrameRect);
            p.restore();

            // Draw arrow for outer container drop indicators
            if (bOuterContainerArea)
            {
                QRectF arrowRect;
                arrowRect.setSize(baseSize);
                arrowRect.setWidth(arrowRect.width() / 4.6);
                arrowRect.setHeight(arrowRect.height() / 2);
                arrowRect.moveCenter(QPointF(0, 0));
                QPolygonF arrow;
                arrow << arrowRect.topLeft()
                    << QPointF(arrowRect.right(), arrowRect.center().y())
                    << arrowRect.bottomLeft();
                p.setPen(Qt::NoPen);
                p.setBrush(iconColor(CDockOverlayCross::Color_Arrow));
                p.setRenderHint(QPainter::Antialiasing, true);
                p.translate(nonAreaRect.center().x(), nonAreaRect.center().y());

                switch (area)
                {
                case Area_Top:
                    p.rotate(-90);
                    break;
                case Area_Right:
                    break;
                case Area_Bottom:
                    p.rotate(90);
                    break;
                case Area_Left:
                    p.rotate(180);
                    break;
                default:
                    break;
                }

                p.drawPolygon(arrow);
            }

            pm.setDevicePixelRatio(dDevicePixelRatio);
            return pm;
        }
    };


    /************************************************************************/
    /* class CDockOverlay                                                   */
    /************************************************************************/
    CDockOverlay::CDockOverlay(QWidget* parent, EMode eMode)
        : Super(parent)
    {
        impl = boost::make_shared<CDockOverlayPrivate>(this);
        impl->m_eMode = eMode;
        impl->m_pCross = new CDockOverlayCross(this);
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::X11BypassWindowManagerHint);
#else
        setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
#endif
        setWindowOpacity(1);
        setWindowTitle("m_pDockOverlay");
        setAttribute(Qt::WA_NoSystemBackground);
        setAttribute(Qt::WA_TranslucentBackground);

        impl->m_pCross->setVisible(false);
        setVisible(false);
    }

    CDockOverlay::~CDockOverlay()
    {
        
    }

    void CDockOverlay::setAllowedAreas(EDockAreaStates areas)
    {
        if (areas == impl->m_allowedAreas)
        {
            return;
        }
        impl->m_allowedAreas = areas;
        impl->m_pCross->reset();
    }

    void CDockOverlay::setAllowedArea(EDockAreaState area, bool bEnable)
    {
        EDockAreaStates areasOld = impl->m_allowedAreas;
        impl->m_allowedAreas.setFlag(area, bEnable);
        if (areasOld != impl->m_allowedAreas)
        {
            impl->m_pCross->reset();
        }
    }

    EDockAreaStates CDockOverlay::allowedAreas() const
    {
        return impl->m_allowedAreas;
    }

    EDockAreaState CDockOverlay::dropAreaUnderCursor() const
    {
        impl->m_nTabIndex = InvalidTabIndex;
        if (!impl->m_pTargetWidget)
        {
            return Area_Default;
        }

        EDockAreaState result = impl->m_pCross->cursorLocation();
        if (result != Area_Default)
        {
            return result;
        }

        QPoint cursorPos = QCursor::pos();
        CDockArea* pDockArea = qobject_cast<CDockArea*>(impl->m_pTargetWidget.data());
        if (!pDockArea && CDockConfig::autoHideFlags().testFlag(AutoHide_Enabled))
        {
            QRect rt = rect();
            const QPoint pt = mapFromGlobal(QCursor::pos());
            if ((pt.x() < impl->sideBarMouseZone(SB_Left))
                && impl->m_allowedAreas.testFlag(Area_LeftAuto))
            {
                result = Area_LeftAuto;
            }
            else if (pt.x() > (rt.width() - impl->sideBarMouseZone(SB_Right))
                && impl->m_allowedAreas.testFlag(Area_RightAuto))
            {
                result = Area_RightAuto;
            }
            else if (pt.y() < impl->sideBarMouseZone(SB_Top)
                && impl->m_allowedAreas.testFlag(Area_TopAuto))
            {
                result = Area_TopAuto;
            }
            else if (pt.y() > (rt.height() - impl->sideBarMouseZone(SB_Bottom))
                && impl->m_allowedAreas.testFlag(Area_BottomAuto))
            {
                result = Area_BottomAuto;
            }

            ESideBarLocation location = toSideBarLocation(result);
            if (location != SB_None)
            {
                IDockPanel* pPanel = qobject_cast<IDockPanel*>(impl->m_pTargetWidget.data());
                CAutoHideSideBar* pSideBar = pPanel->autoHideSideBar(location);
                if (pSideBar->isVisible())
                {
                    impl->m_nTabIndex = pSideBar->tabInsertIndexAt(pSideBar->mapFromGlobal(cursorPos));
                }
            }
            return result;
        }
        else if (!pDockArea)
        {
            return result;
        }

        if (pDockArea->allowedAreas().testFlag(Area_Center)
            && !pDockArea->titleBar()->isHidden()
            && pDockArea->titleBarGeometry().contains(pDockArea->mapFromGlobal(cursorPos)))
        {
            CDockTabBar* pTabBar = pDockArea->titleBar()->tabBar();
            impl->m_nTabIndex = pTabBar->tabInsertIndexAt(pTabBar->mapFromGlobal(cursorPos));
            return Area_Center;
        }

        return result;
    }

    r_int32 CDockOverlay::tabIndexUnderCursor() const
    {
        return impl->m_nTabIndex;
    }

    EDockAreaState CDockOverlay::visibleDropAreaUnderCursor() const
    {
        if (isHidden() || !impl->m_bDropPreviewEnabled)
        {
            return Area_Default;
        }
        else
        {
            return dropAreaUnderCursor();
        }
    }

    EDockAreaState CDockOverlay::showOverlay(QWidget* target)
    {
        if (impl->m_pTargetWidget == target)
        {
            // Hint: We could update geometry of pOverlay here.
            EDockAreaState da = dropAreaUnderCursor();
            if (da != impl->m_lastLocation)
            {
                repaint();
                impl->m_lastLocation = da;
            }
            return da;
        }

        impl->m_pTargetWidget = target;
        impl->m_lastLocation = Area_Default;

        // Move it over the target.
        hide();
        resize(target->size());
        QPoint ptTopLeft = target->mapToGlobal(target->rect().topLeft());
        move(ptTopLeft);
        show();
        impl->m_pCross->updatePosition();
        impl->m_pCross->updateOverlayIcons();
        return dropAreaUnderCursor();
    }

    void CDockOverlay::hideOverlay()
    {
        hide();
        impl->m_pTargetWidget.clear();
        impl->m_lastLocation = Area_Default;
        impl->m_dropAreaRect = QRect();
    }

    void CDockOverlay::enableDropPreview(bool bEnable)
    {
        impl->m_bDropPreviewEnabled = bEnable;
        update();
    }

    bool CDockOverlay::dropPreviewEnabled() const
    {
        return impl->m_bDropPreviewEnabled;
    }

    void CDockOverlay::paintEvent(QPaintEvent* e)
    {
        Q_UNUSED(e);

        // Draw rect based on location
        if (!impl->m_bDropPreviewEnabled)
        {
            impl->m_dropAreaRect = QRect();
            return;
        }

        QRect r = rect();
        const EDockAreaState da = dropAreaUnderCursor();
        double factor = (CDockOverlay::Overlay_Container == impl->m_eMode) ? 3 : 2;

        switch (da)
        {
        case Area_Top: r.setHeight(r.height() / factor); break;
        case Area_Right: r.setX(r.width() * (1 - 1 / factor)); break;
        case Area_Bottom: r.setY(r.height() * (1 - 1 / factor)); break;
        case Area_Left: r.setWidth(r.width() / factor); break;
        case Area_Center: r = rect(); break;
        case Area_LeftAuto: r.setWidth(impl->sideBarOverlaySize(SB_Left)); break;
        case Area_RightAuto: r.setX(r.width() - impl->sideBarOverlaySize(SB_Right)); break;
        case Area_TopAuto: r.setHeight(impl->sideBarOverlaySize(SB_Top)); break;
        case Area_BottomAuto: r.setY(r.height() - impl->sideBarOverlaySize(SB_Bottom)); break;
        default: return;
        }

        QPainter painter(this);
        QColor color = palette().color(QPalette::Active, QPalette::Highlight);
        QPen pen = painter.pen();
        pen.setColor(color.darker(120));
        pen.setStyle(Qt::SolidLine);
        pen.setWidth(1);
        pen.setCosmetic(true);
        painter.setPen(pen);
        color = color.lighter(130);
        color.setAlpha(64);
        painter.setBrush(color);
        painter.drawRect(r.adjusted(0, 0, -1, -1));
        impl->m_dropAreaRect = r;
    }

    QRect CDockOverlay::dropOverlayRect() const
    {
        return impl->m_dropAreaRect;
    }

    void CDockOverlay::showEvent(QShowEvent* e)
    {
        impl->m_pCross->show();
        QFrame::showEvent(e);
    }

    void CDockOverlay::hideEvent(QHideEvent* e)
    {
        impl->m_pCross->hide();
        QFrame::hideEvent(e);
    }

    bool CDockOverlay::event(QEvent* e)
    {
        bool result = Super::event(e);
        if (e->type() == QEvent::Polish)
        {
            impl->m_pCross->setupOverlayCross(impl->m_eMode);
        }
        return result;
    }

    static r_int32 areaAlignment(const EDockAreaState area)
    {
        switch (area)
        {
        case Area_Top: return (r_int32)Qt::AlignHCenter | Qt::AlignBottom;
        case Area_Right: return (r_int32)Qt::AlignLeft | Qt::AlignVCenter;
        case Area_Bottom: return (r_int32)Qt::AlignHCenter | Qt::AlignTop;
        case Area_Left: return (r_int32)Qt::AlignRight | Qt::AlignVCenter;
        case Area_Center:  return (r_int32)Qt::AlignCenter;
        default: return Qt::AlignCenter;
        }
    }


    /************************************************************************/
    /* class CDockOverlayCross                                              */
    /************************************************************************/
    CDockOverlayCross::CDockOverlayCross(CDockOverlay* pOverlay)
        : Super("", pOverlay->parentWidget())
    {
        impl = boost::make_shared<CDockOverlayCrossPrivate>(this);
        impl->m_pDockOverlay = pOverlay;
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::X11BypassWindowManagerHint);
#else
        setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
#endif
        setWindowTitle("DockOverlayCross");
        setAttribute(Qt::WA_TranslucentBackground);

        impl->m_pGridLayout = new QGridLayout();
        impl->m_pGridLayout->setSpacing(0);
        setLayout(impl->m_pGridLayout);
    }

    CDockOverlayCross::~CDockOverlayCross()
    {

    }

    void CDockOverlayCross::setupOverlayCross(CDockOverlay::EMode eMode)
    {
        impl->m_eMode = eMode;

        QHash<EDockAreaState, QWidget*> areaWidgets;
        areaWidgets.insert(Area_Top, impl->createDropIndicatorWidget(Area_Top, eMode));
        areaWidgets.insert(Area_Right, impl->createDropIndicatorWidget(Area_Right, eMode));
        areaWidgets.insert(Area_Bottom, impl->createDropIndicatorWidget(Area_Bottom, eMode));
        areaWidgets.insert(Area_Left, impl->createDropIndicatorWidget(Area_Left, eMode));
        areaWidgets.insert(Area_Center, impl->createDropIndicatorWidget(Area_Center, eMode));

#if QT_VERSION >= 0x050600
        impl->m_dLastDevicePixelRatio = devicePixelRatioF();
#else
        impl->m_dLastDevicePixelRatio = devicePixelRatio();
#endif
        setAreaWidgets(areaWidgets);
        impl->m_bUpdateRequired = false;
    }

    void CDockOverlayCross::updateOverlayIcons()
    {
        if (windowHandle()->devicePixelRatio() == impl->m_dLastDevicePixelRatio)
        {
            return;
        }

        for (QWidget* pWidget : impl->m_dropIndicatorWidgets)
        {
            impl->updateDropIndicatorIcon(pWidget);
        }
#if QT_VERSION >= 0x050600
        impl->m_dLastDevicePixelRatio = devicePixelRatioF();
#else
        impl->m_dLastDevicePixelRatio = devicePixelRatio();
#endif
    }

    void CDockOverlayCross::setIconColor(EIconColor eColorIndex, const QColor& color)
    {
        impl->m_iconColors[eColorIndex] = color;
        impl->m_bUpdateRequired = true;
    }

    QColor CDockOverlayCross::iconColor(EIconColor eColorIndex) const
    {
        return impl->m_iconColors[eColorIndex];
    }

    void CDockOverlayCross::setAreaWidgets(const QHash<EDockAreaState, QWidget*>& widgets)
    {
        // Delete old widgets.
        QMutableHashIterator<EDockAreaState, QWidget*> iter(impl->m_dropIndicatorWidgets);
        while (iter.hasNext())
        {
            iter.next();
            QWidget* pWidget = iter.value();
            impl->m_pGridLayout->removeWidget(pWidget);
            tku::safeDeletePtr(pWidget);
            iter.remove();
        }

        // Insert new widgets into grid.
        impl->m_dropIndicatorWidgets = widgets;
        QHashIterator<EDockAreaState, QWidget*> iter2(impl->m_dropIndicatorWidgets);
        while (iter2.hasNext())
        {
            iter2.next();
            const EDockAreaState area = iter2.key();
            QWidget* pWidget = iter2.value();
            QPoint pt = impl->areaGridPosition(area);
            impl->m_pGridLayout->addWidget(pWidget, pt.x(), pt.y(), (Qt::Alignment)areaAlignment(area));
        }

        if (CDockOverlay::Overlay_DockArea == impl->m_eMode)
        {
            impl->m_pGridLayout->setContentsMargins(0, 0, 0, 0);
            impl->m_pGridLayout->setRowStretch(0, 1);
            impl->m_pGridLayout->setRowStretch(1, 0);
            impl->m_pGridLayout->setRowStretch(2, 0);
            impl->m_pGridLayout->setRowStretch(3, 0);
            impl->m_pGridLayout->setRowStretch(4, 1);

            impl->m_pGridLayout->setColumnStretch(0, 1);
            impl->m_pGridLayout->setColumnStretch(1, 0);
            impl->m_pGridLayout->setColumnStretch(2, 0);
            impl->m_pGridLayout->setColumnStretch(3, 0);
            impl->m_pGridLayout->setColumnStretch(4, 1);
        }
        else
        {
            impl->m_pGridLayout->setContentsMargins(4, 4, 4, 4);
            impl->m_pGridLayout->setRowStretch(0, 0);
            impl->m_pGridLayout->setRowStretch(1, 1);
            impl->m_pGridLayout->setRowStretch(2, 1);
            impl->m_pGridLayout->setRowStretch(3, 1);
            impl->m_pGridLayout->setRowStretch(4, 0);

            impl->m_pGridLayout->setColumnStretch(0, 0);
            impl->m_pGridLayout->setColumnStretch(1, 1);
            impl->m_pGridLayout->setColumnStretch(2, 1);
            impl->m_pGridLayout->setColumnStretch(3, 1);
            impl->m_pGridLayout->setColumnStretch(4, 0);
        }
        reset();
    }

    EDockAreaState CDockOverlayCross::cursorLocation() const
    {
        const QPoint pt = mapFromGlobal(QCursor::pos());
        QHashIterator<EDockAreaState, QWidget*> iter(impl->m_dropIndicatorWidgets);
        while (iter.hasNext())
        {
            iter.next();
            if (impl->m_pDockOverlay->allowedAreas().testFlag(iter.key())
                && iter.value()
                && iter.value()->isVisible()
                && iter.value()->geometry().contains(pt))
            {
                return iter.key();
            }
        }
        return Area_Default;
    }

    void CDockOverlayCross::showEvent(QShowEvent* e)
    {
        if (impl->m_bUpdateRequired)
        {
            setupOverlayCross(impl->m_eMode);
        }
        updatePosition();
    }

    void CDockOverlayCross::updatePosition()
    {
        resize(impl->m_pDockOverlay->size());
        QPoint ptTopLeft = impl->m_pDockOverlay->pos();
        QPoint ptOffest((width() - impl->m_pDockOverlay->width()) / 2, (height() - impl->m_pDockOverlay->height()) / 2);
        QPoint ptCrossTopLeft = ptTopLeft - ptOffest;
        move(ptCrossTopLeft);
    }

    void CDockOverlayCross::reset()
    {
        QList<EDockAreaState> allAreas;
        allAreas << Area_Top << Area_Right
            << Area_Bottom << Area_Left << Area_Center;
        const EDockAreaStates areas = impl->m_pDockOverlay->allowedAreas();

        // Update visibility of area widgets based on allowedAreas.
        for (r_int32 i = 0; i < allAreas.count(); ++i)
        {
            QPoint pt = impl->areaGridPosition(allAreas.at(i));
            QLayoutItem* pItem = impl->m_pGridLayout->itemAtPosition(pt.x(), pt.y());
            if (pItem && nullptr != pItem->widget())
            {
                pItem->widget()->setVisible(areas.testFlag(allAreas.at(i)));
            }
        }
    }

    void CDockOverlayCross::setIconColors(const QString& qsColors)
    {
        static const QMap<QString, r_int32> colorCompenentStringMap{
            {"Frame", CDockOverlayCross::Color_Frame},
            {"Background", CDockOverlayCross::Color_WindowBackground},
            {"Overlay", CDockOverlayCross::Color_Overlay},
            {"arrow", CDockOverlayCross::Color_Arrow},
            {"Shadow", CDockOverlayCross::Color_Shadow} 
        };

#if (QT_VERSION < QT_VERSION_CHECK(5, 14, 0))
        Qt::SplitBehaviorFlags skipParts = QString::SkipEmptyParts;
#else
        Qt::SplitBehaviorFlags skipParts = Qt::SkipEmptyParts;
#endif
        QStringList colorList = qsColors.split(' ', skipParts);
        for (const QString& qsColor : colorList)
        {
            QStringList componentColor = qsColor.split('=', skipParts);
            r_int32 nComponent = colorCompenentStringMap.value(componentColor[0], -1);
            if (nComponent < 0)
            {
                continue;
            }
            impl->m_iconColors[nComponent] = QColor(componentColor[1]);
        }

        impl->m_bUpdateRequired = true;
    }

    QString CDockOverlayCross::iconColors() const
    {
        return QString();
    }
} // namespace tkb
// EOF CDockOverlay.cpp

