#include "CDockBerth.h"
#include "CDockContainer.h"
#include "CDockPanel.h"
#include "CDockTabControl.h"

namespace LKB
{
    /************************************************************************/
    /* class CDockBerth                                                     */
    /************************************************************************/
    CDockBerth::CDockBerth(CDockBerthMode eMode, QWidget* parent/* = NULL*/)
        : CFrame(parent)
        , m_eMode(eMode)
        , m_eLastAreaState(EArea_DefaultDock)
        , m_allowedStates(EArea_DefaultDock)
        , m_pCross(NULL)
        , m_bPreviewEnabled(true)
    {
#ifdef Q_OS_LINUX
        setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::X11BypassWindowManagerHint);
#else
        setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
#endif
        setWindowOpacity(1.0);
        setWindowTitle("dockBerth");
        setAttribute(Qt::WA_NoSystemBackground);
        setAttribute(Qt::WA_TranslucentBackground);

        m_pCross = new CDockBerthCross(this);
        m_pCross->setVisible(false);
        setVisible(false);
    }

    CDockBerth::~CDockBerth()
    {

    }

    bool CDockBerth::previewEnabled() const
    {
        return m_bPreviewEnabled;
    }

    void CDockBerth::setPreviewEnabled(bool bEnabled)
    {
        m_bPreviewEnabled = bEnabled;
        update();
    }

    QRect CDockBerth::dropBerthRect() const
    {
        return m_rctArea;
    }

    EDockAreaStates CDockBerth::allowedAreaStates() const
    {
        return m_allowedStates;
    }

    void CDockBerth::setAllowedAreaStates(EDockAreaStates eStates)
    {
        if (eStates == m_allowedStates)
        {
            return;
        }

        m_allowedStates = eStates;
        if (m_pCross)
        {
            m_pCross->reset();
        }
    }

    EDockAreaState CDockBerth::dockAreaStateUnderCursor() const
    {
        EDockAreaState state = EArea_DefaultDock;
        if (!m_pCross)
        {
            return state;
        }

        state = m_pCross->allowedAreaState();
        if (EArea_DefaultDock != state)
        {
            return state;
        }

        CDockContainer* pContainer = qobject_cast<CDockContainer*>(m_targetWidget.data());
        if (!pContainer)
        {
            return state;
        }

        if (pContainer->allowedStates().testFlag(EArea_CenterDock)
            && !pContainer->tabControl()->isHidden()
            && pContainer->tabControlGeometry().contains(pContainer->mapFromGlobal(QCursor::pos())))
        {
            return EArea_CenterDock;
        }
        return state;
    }

    EDockAreaState CDockBerth::visibleDropAreaStateUnderCursor() const
    {
        if (isHidden() || !m_bPreviewEnabled)
        {
            return EArea_DefaultDock;
        }
        else
        {
            return dockAreaStateUnderCursor();
        }
    }

    EDockAreaState CDockBerth::showBerth(QWidget* target)
    {
        if (!target)
        {
            return EArea_DefaultDock;
        }

        if (target == m_targetWidget)
        {
            EDockAreaState state = dockAreaStateUnderCursor();
            if (state != m_eLastAreaState)
            {
                repaint();
                m_eLastAreaState = state;
            }
            return state;
        }

        m_targetWidget = target;
        m_eLastAreaState = EArea_DefaultDock;

        resize(target->size());
        QPoint TopLeft = target->mapToGlobal(target->rect().topLeft());
        move(TopLeft);
        show();

        if (m_pCross)
        {
            m_pCross->updatePosition();
            m_pCross->updateDockBerthIcons();
        }
        return dockAreaStateUnderCursor();
    }

    void CDockBerth::hideBerth()
    {
        hide();
        m_targetWidget.clear();
        m_eLastAreaState = EArea_DefaultDock;
        m_rctArea = QRect();
    }

    bool CDockBerth::event(QEvent* e)
    {
        bool bResult = CFrame::event(e);
        if (m_pCross && QEvent::Polish == e->type())
        {
            m_pCross->setupBerthCrossMode(m_eMode);
        }
        return bResult;
    }

    void CDockBerth::paintEvent(QPaintEvent* e)
    {
        if (!m_bPreviewEnabled)
        {
            m_rctArea = QRect();
            return;
        }

        const EDockAreaState state = dockAreaStateUnderCursor();
        double dFactor = (EBerth_Mode_Border == m_eMode) ? 3 : 2;

        QRect rct = rect();
        switch (state)
        {
        case EArea_TopDock:
            rct.setHeight(rct.height() / dFactor);
            break;
        case EArea_RightDock:
            rct.setX(rct.width() * (1 - 1 / dFactor));
            break;
        case EArea_BottomDock:
            rct.setY(rct.height() * (1 - 1 / dFactor));
            break;
        case EArea_LeftDock:
            rct.setWidth(rct.width() / dFactor);
            break;
        default:
            break;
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
        painter.drawRect(rct.adjusted(0, 0, -1, -1));
        m_rctArea = rct;
    }

    void CDockBerth::showEvent(QShowEvent* e)
    {
        if (m_pCross)
        {
            m_pCross->show();
        }
        CFrame::showEvent(e);
    }

    void CDockBerth::hideEvent(QHideEvent* e)
    {
        if (m_pCross)
        {
            m_pCross->hide();
        }
        CFrame::hideEvent(e);
    }


    /************************************************************************/
    /* class CDockBerthCross                                                */
    /************************************************************************/
    CDockBerthCross::CDockBerthCross(CDockBerth* berth)
        : CWidget("dock_berth_cross", berth)
        , m_pParentBerth(berth)
        , m_dLastDevicePixelRatio(0.0)
        , m_eMode(EBerth_Mode_Center)
        , m_bUpdateRequired(false)
        , m_pGridLayout(NULL)
    {
#ifdef Q_OS_LINUX
        setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::X11BypassWindowManagerHint);
#else
        setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
#endif
        setWindowTitle("dockBerthCross");
        setAttribute(Qt::WA_TranslucentBackground);

        m_pGridLayout = new QGridLayout();
        m_pGridLayout->setSpacing(0);
        setLayout(m_pGridLayout);
    }

    CDockBerthCross::~CDockBerthCross()
    {

    }

    EDockAreaState CDockBerthCross::allowedAreaState() const
    {
        const QPoint pt = mapFromGlobal(QCursor::pos());
        QHashIterator<EDockAreaState, QWidget*> iter(m_dropIndicatorWidgets);
        while (iter.hasNext())
        {
            iter.next();
            if (m_pParentBerth->allowedAreaStates().testFlag(iter.key())
                && iter.value()
                && iter.value()->isVisible()
                && iter.value()->geometry().contains(pt))
            {
                return iter.key();
            }
        }
        return EArea_DefaultDock;
    }

    void CDockBerthCross::updatePosition()
    {
        if (m_pParentBerth)
        {
            resize(m_pParentBerth->size());
            QPoint topLeft = m_pParentBerth->pos();
            QPoint offest((width() - m_pParentBerth->width()) / 2, (height() - m_pParentBerth->height()) / 2);
            QPoint crossTopLeft = topLeft - offest;
            move(crossTopLeft);
        }
    }

    void CDockBerthCross::updateDockBerthIcons()
    {
        if (windowHandle()->devicePixelRatio() == m_dLastDevicePixelRatio)
        {
            return;
        }

        for (QWidget* pWidget : m_dropIndicatorWidgets)
        {
            updateDropIndicatorIcon(pWidget);
        }

#if QT_VERSION >= 0x050600
        m_dLastDevicePixelRatio = devicePixelRatioF();
#else
        m_dLastDevicePixelRatio = devicePixelRatio();
#endif
    }

    void CDockBerthCross::setupBerthCrossMode(CDockBerthMode eMode)
    {
        m_eMode = eMode;

        QHash<EDockAreaState, QWidget*> widgets;
        widgets.insert(EArea_TopDock, createDropIndicatorWidget(EArea_TopDock, eMode));
        widgets.insert(EArea_RightDock, createDropIndicatorWidget(EArea_RightDock, eMode));
        widgets.insert(EArea_BottomDock, createDropIndicatorWidget(EArea_BottomDock, eMode));
        widgets.insert(EArea_LeftDock, createDropIndicatorWidget(EArea_LeftDock, eMode));
        widgets.insert(EArea_CenterDock, createDropIndicatorWidget(EArea_CenterDock, eMode));

#if QT_VERSION >= 0x050600
        m_dLastDevicePixelRatio = devicePixelRatioF();
#else
        m_dLastDevicePixelRatio = devicePixelRatio();
#endif
        setBerthWidgets(widgets);
        m_bUpdateRequired = false;
    }

    void CDockBerthCross::setBerthWidgets(const QHash<EDockAreaState, QWidget*>& widgets)
    {
        if (!m_pGridLayout)
        {
            return;
        }

        // Delete old widgets.
        QMutableHashIterator<EDockAreaState, QWidget*> iter(m_dropIndicatorWidgets);
        while (iter.hasNext())
        {
            iter.next();
            QWidget* pWidget = iter.value();
            m_pGridLayout->removeWidget(pWidget);
            delete pWidget;
            pWidget = NULL;
            iter.remove();
        }

        // Insert new widgets into grid.
        m_dropIndicatorWidgets = widgets;
        QHashIterator<EDockAreaState, QWidget*> iter2(m_dropIndicatorWidgets);
        while (iter2.hasNext())
        {
            iter2.next();
            const EDockAreaState state = iter2.key();
            QWidget* pWidget = iter2.value();
            QPoint pt = gridPosition(state);
            m_pGridLayout->addWidget(pWidget, pt.x(), pt.y(), (Qt::Alignment)berthAlignment(state));
        }

        if (EBerth_Mode_Center == m_eMode)
        {
            m_pGridLayout->setContentsMargins(0, 0, 0, 0);
            m_pGridLayout->setRowStretch(0, 1);
            m_pGridLayout->setRowStretch(1, 0);
            m_pGridLayout->setRowStretch(2, 0);
            m_pGridLayout->setRowStretch(3, 0);
            m_pGridLayout->setRowStretch(4, 1);

            m_pGridLayout->setColumnStretch(0, 1);
            m_pGridLayout->setColumnStretch(1, 0);
            m_pGridLayout->setColumnStretch(2, 0);
            m_pGridLayout->setColumnStretch(3, 0);
            m_pGridLayout->setColumnStretch(4, 1);
        }
        else
        {
            m_pGridLayout->setContentsMargins(4, 4, 4, 4);
            m_pGridLayout->setRowStretch(0, 0);
            m_pGridLayout->setRowStretch(1, 1);
            m_pGridLayout->setRowStretch(2, 1);
            m_pGridLayout->setRowStretch(3, 1);
            m_pGridLayout->setRowStretch(4, 0);

            m_pGridLayout->setColumnStretch(0, 0);
            m_pGridLayout->setColumnStretch(1, 1);
            m_pGridLayout->setColumnStretch(2, 1);
            m_pGridLayout->setColumnStretch(3, 1);
            m_pGridLayout->setColumnStretch(4, 0);
        }
        reset();
    }

    void CDockBerthCross::setIconColor(EBerthColor colorIndex, const QColor& color)
    {
        m_iconColors[colorIndex] = color;
        m_bUpdateRequired = true;
    }

    void CDockBerthCross::showEvent(QShowEvent* e)
    {
        if (m_bUpdateRequired)
        {
            setupBerthCrossMode(m_eMode);
        }
        this->updatePosition();
    }

    void CDockBerthCross::reset()
    {
        QList<EDockAreaState> allStates;
        allStates << EArea_TopDock << EArea_RightDock << EArea_BottomDock << EArea_LeftDock << EArea_CenterDock;
        const EDockAreaStates allowedStates = m_pParentBerth->allowedAreaStates();

        // Update visibility of area widgets based on allowedAreas.
        for (EDockAreaState state : allStates)
        {
            QPoint pt = gridPosition(state);
            QLayoutItem* pItem = m_pGridLayout->itemAtPosition(pt.x(), pt.y());
            if (pItem && NULL != pItem->widget())
            {
                pItem->widget()->setVisible(allowedStates.testFlag(state));
            }
        }
    }

    void CDockBerthCross::updateDropIndicatorIcon(QWidget* pWidget)
    {
        QLabel* lb = qobject_cast<QLabel*>(pWidget);
        const double dMetric = dropIndicatiorWidth(lb);
        const QSizeF size(dMetric, dMetric);

        int nArea = lb->property("dockAreaState").toInt();
        lb->setPixmap(createHighDpiDropIndicatorPixmap(size, (EDockAreaState)nArea, m_eMode));
    }

    QColor CDockBerthCross::iconColor(EBerthColor colorIndex)
    {
        QColor color = m_iconColors[colorIndex];
        if (!color.isValid())
        {
            color = defaultIconColor(colorIndex);
            m_iconColors[colorIndex] = color;
        }
        return color;
    }

    QColor CDockBerthCross::defaultIconColor(EBerthColor colorIndex)
    {
        if (m_pParentBerth)
        {
            QPalette pal = m_pParentBerth->palette();
            switch (colorIndex)
            {
            case FRAMECOLOR: return pal.color(QPalette::Active, QPalette::Highlight);
            case WINDOWBACKGROUNDCOLOR: return pal.color(QPalette::Active, QPalette::Base);
            case OVERLAYCOLOR:
                {
                    QColor Color = pal.color(QPalette::Active, QPalette::Highlight);
                    Color.setAlpha(64);
                    return Color;
                }
                break;

            case ARROWCOLOR: return pal.color(QPalette::Active, QPalette::Base);
            case SHADOWCOLOR: return QColor(0, 0, 0, 64);
            default:
                return QColor();
            }
        }
        return QColor();
    }

    QPoint CDockBerthCross::gridPosition(const EDockAreaState state)
    {
        if (EBerth_Mode_Center == m_eMode)
        {
            switch (state)
            {
            case EArea_TopDock: return QPoint(1, 2);
            case EArea_RightDock: return QPoint(2, 3);
            case EArea_BottomDock: return QPoint(3, 2);
            case EArea_LeftDock: return QPoint(2, 1);
            case EArea_CenterDock: return QPoint(2, 2);
            default: return QPoint();
            }
        }
        else
        {
            switch (state)
            {
            case EArea_TopDock: return QPoint(0, 2);
            case EArea_RightDock: return QPoint(2, 4);
            case EArea_BottomDock: return QPoint(4, 2);
            case EArea_LeftDock: return QPoint(2, 0);
            case EArea_CenterDock: return QPoint(2, 2);
            default: return QPoint();
            }
        }
    }

    int CDockBerthCross::berthAlignment(const EDockAreaState state)
    {
        switch (state)
        {
        case EArea_TopDock: return (int)Qt::AlignHCenter | Qt::AlignBottom;
        case EArea_RightDock: return (int)Qt::AlignLeft | Qt::AlignVCenter;
        case EArea_BottomDock: return (int)Qt::AlignHCenter | Qt::AlignTop;
        case EArea_LeftDock: return (int)Qt::AlignRight | Qt::AlignVCenter;
        case EArea_CenterDock:  return (int)Qt::AlignCenter;
        default: return Qt::AlignCenter;
        }
    }

    double CDockBerthCross::dropIndicatiorWidth(QLabel* lb) const
    {
#ifdef Q_OS_LINUX
        Q_UNUSED(lb)
            return 40;
#else
        return static_cast<double>(lb->fontMetrics().height()) * 3.f;
#endif
    }

    QWidget* CDockBerthCross::createDropIndicatorWidget(EDockAreaState state, CDockBerthMode eMode)
    {
        QLabel* lb = new QLabel();
        lb->setObjectName("dockBerthCrossLabel");

        const double dMetric = dropIndicatiorWidth(lb);
        const QSizeF size(dMetric, dMetric);

        lb->setPixmap(createHighDpiDropIndicatorPixmap(size, state, eMode));
        lb->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
        lb->setAttribute(Qt::WA_TranslucentBackground);
        lb->setProperty("dockAreaState", state);
        return lb;
    }

    QPixmap CDockBerthCross::createHighDpiDropIndicatorPixmap(const QSizeF& size, EDockAreaState state, CDockBerthMode eMode)
    {
        if (!m_pParentBerth)
        {
            return QPixmap();
        }

        QColor borderColor = iconColor(FRAMECOLOR);
        QColor backgroundColor = iconColor(WINDOWBACKGROUNDCOLOR);

#if QT_VERSION >= 0x050600
        double dDevicePixelRatio = m_pParentBerth->window()->devicePixelRatioF();
#else
        double dDevicePixelRatio = m_pParentBerth->window()->devicePixelRatio();
#endif
        QSizeF pixmapSize = size * dDevicePixelRatio;
        QPixmap pm(pixmapSize.toSize());
        pm.fill(QColor(0, 0, 0, 0));

        QPainter painter(&pm);
        QPen pen = painter.pen();
        QRectF shadowRect(pm.rect());
        QRectF baseRect;
        baseRect.setSize(shadowRect.size() * 0.7);
        baseRect.moveCenter(shadowRect.center());

        // Fill
        QColor shadowColor = iconColor(SHADOWCOLOR);
        if (shadowColor.alpha() == 255)
        {
            shadowColor.setAlpha(64);
        }
        painter.fillRect(shadowRect, shadowColor);

        // Drop area rect.
        painter.save();
        QRectF areaRect;
        QLineF areaLine;
        QRectF nonAreaRect;
        switch (state)
        {
        case EArea_TopDock:
            {
                areaRect = QRectF(baseRect.x(), baseRect.y(), baseRect.width(), baseRect.height() * .5f);
                nonAreaRect = QRectF(baseRect.x(), shadowRect.height() * .5f, baseRect.width(), baseRect.height() * .5f);
                areaLine = QLineF(areaRect.bottomLeft(), areaRect.bottomRight());
            }
            break;

        case EArea_RightDock:
            {
                areaRect = QRectF(shadowRect.width() * .5f, baseRect.y(), baseRect.width() * .5f, baseRect.height());
                nonAreaRect = QRectF(baseRect.x(), baseRect.y(), baseRect.width() * .5f, baseRect.height());
                areaLine = QLineF(areaRect.topLeft(), areaRect.bottomLeft());
            }
            break;

        case EArea_BottomDock:
            {
                areaRect = QRectF(baseRect.x(), shadowRect.height() * .5f, baseRect.width(), baseRect.height() * .5f);
                nonAreaRect = QRectF(baseRect.x(), baseRect.y(), baseRect.width(), baseRect.height() * .5f);
                areaLine = QLineF(areaRect.topLeft(), areaRect.topRight());
            }
            break;

        case EArea_LeftDock:
            {
                areaRect = QRectF(baseRect.x(), baseRect.y(), baseRect.width() * .5f, baseRect.height());
                nonAreaRect = QRectF(shadowRect.width() * .5f, baseRect.y(), baseRect.width() * .5f, baseRect.height());
                areaLine = QLineF(areaRect.topRight(), areaRect.bottomRight());
            }
            break;

        default:
            break;
        }

        QSizeF baseSize = baseRect.size();
        if (EBerth_Mode_Border == eMode && EArea_CenterDock != state)
        {
            baseRect = areaRect;
        }

        painter.fillRect(baseRect, backgroundColor);
        if (areaRect.isValid())
        {
            pen = painter.pen();
            pen.setColor(borderColor);
            QColor Color = iconColor(OVERLAYCOLOR);
            if (Color.alpha() == 255)
            {
                Color.setAlpha(64);
            }
            painter.setBrush(Color);
            painter.setPen(Qt::NoPen);
            painter.drawRect(areaRect);

            pen = painter.pen();
            pen.setWidth(1);
            pen.setColor(borderColor);
            pen.setStyle(Qt::DashLine);
            painter.setPen(pen);
            painter.drawLine(areaLine);
        }
        painter.restore();

        painter.save();
        // Draw outer border
        pen = painter.pen();
        pen.setColor(borderColor);
        pen.setWidth(1);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(pen);
        painter.drawRect(baseRect);

        // draw window title bar
        painter.setBrush(borderColor);
        QRectF ContainerRect(baseRect.topLeft(), QSizeF(baseRect.width(), baseSize.height() / 10));
        painter.drawRect(ContainerRect);
        painter.restore();

        // Draw arrow for outer container drop indicators
        if (EBerth_Mode_Border == eMode && EArea_CenterDock != state)
        {
            QRectF arrowRect;
            arrowRect.setSize(baseSize);
            arrowRect.setWidth(arrowRect.width() / 4.6);
            arrowRect.setHeight(arrowRect.height() / 2);
            arrowRect.moveCenter(QPointF(0, 0));
            QPolygonF pgf;
            pgf << arrowRect.topLeft()
                << QPointF(arrowRect.right(), arrowRect.center().y())
                << arrowRect.bottomLeft();
            painter.setPen(Qt::NoPen);
            painter.setBrush(iconColor(ARROWCOLOR));
            painter.setRenderHint(QPainter::Antialiasing, true);
            painter.translate(nonAreaRect.center().x(), nonAreaRect.center().y());

            switch (state)
            {
            case EArea_TopDock:
                painter.rotate(-90);
                break;
            case EArea_RightDock:
                break;
            case EArea_BottomDock:
                painter.rotate(90);
                break;
            case EArea_LeftDock:
                painter.rotate(180);
                break;
            default:
                break;
            }

            painter.drawPolygon(pgf);
        }

        pm.setDevicePixelRatio(dDevicePixelRatio);
        return pm;
    }

}