#include "CCustomWindow.h"
#include <UiResource/CImage.h>
#include <utils_ui/commonFunc.h>
#include <utils/Func/commonFunc.h>
#include <QWidget/CustomWidget/Component/CSystemButtonBar.h>
#include <QWidget/CustomWidget/Component/CThemeAnimationWidget.h>

namespace tkb
{
    /************************************************************************/
    /* class CCustomWindow                                                  */
    /************************************************************************/
    CCustomWindow::CCustomWindow(
        r_int32 nTitleHeight, 
        QString qsTitle,
        QString qsWindowIcon,
        QWidget* parent /*= nullptr*/,
        Qt::WindowFlags flags /*= Qt::Window*/
    )
        : CWindow(parent, Qt::FramelessWindowHint | Qt::WindowMaximizeButtonHint | Qt::WindowMinimizeButtonHint | Qt::WindowSystemMenuHint)
        , c_nTitleHeight(nTitleHeight)
        , m_bMaximized(false)
        , m_pThemeAnimationWidget(nullptr)
        , m_bDragging(false)
        , m_bDragWasMaximized(false)
        , m_nResizeDir(0)
    {
        m_pSystemButtonBar = new CSystemButtonBar(SystemButton::ID_BtnThemeChange | SystemButton::ID_BtnMinimize | SystemButton::ID_BtnMaximize | SystemButton::ID_BtnClose, this);
        m_pSystemButtonBar->raise();

        setTitle(qsTitle);
        setIcon(qsWindowIcon);
        //setAttribute(Qt::WA_TranslucentBackground);
        setMouseTracking(true);
    }

    CCustomWindow::~CCustomWindow()
    {

    }

    bool CCustomWindow::maximized() const
    {
        return m_bMaximized;
    }

    void CCustomWindow::showInRect(QRect rt)
    {
        m_bMaximized = false;
        rt = confirmRectInScreen(rt, 0);
        if (geometry().size() != rt.size())
        {
            setGeometry(rt);
        }
        else
        {
            setGeometry(rt);
            resetLayout(size());
        }
        show();
        update();
    }

    void CCustomWindow::showInScreen(r_int32 nScreenID)
    {
        if (nScreenID < 0 || nScreenID >= qApp->screens().size())
        {
            nScreenID = 0;
        }
        m_bMaximized = true;
        QRect rt = qApp->screens().at(nScreenID)->availableGeometry();
        if (m_rtNormal.isEmpty())
        {
            m_rtNormal = centerRect(rt, WINDOW_DEFULAT_WIDTH, WINDOW_DEFULAT_HEIGHT);
        }
        else
        {
            m_rtNormal = geometry();
        }
        rt = confirmRectInScreen(rt, 0);
        if (geometry().size() != rt.size())
        {
            setGeometry(rt);
        }
        else
        {
            setGeometry(rt);
            resetLayout(size());
        }
        show();
        update();
    }

    QRect CCustomWindow::getInnerRect()
    {
        return QRect(0, 0, width(), height() - c_nTitleHeight);
    }

    void CCustomWindow::setInnerRect(QRect rt)
    {
        QRect rect(rt.left(),
            rt.top() - c_nTitleHeight,
            rt.width(),
            rt.height() + c_nTitleHeight);
        setGeometry(rect);
        resetLayout(size());
        update();
    }

    r_int32 CCustomWindow::getSystemBarWidth() const
    {
        TK_NULL(m_pSystemButtonBar, 0);

        return m_pSystemButtonBar->width();
    }

    void CCustomWindow::leaveEvent(QEvent* e)
    {
        CWindow::leaveEvent(e);
    }

    void CCustomWindow::moveEvent(QMoveEvent* e)
    {
        CWindow::moveEvent(e);
    }

    void CCustomWindow::showEvent(QShowEvent* e)
    {
        CWindow::showEvent(e);
    }

    void CCustomWindow::paintEvent(QPaintEvent* e)
    {
        CWindow::paintEvent(e);
    }

    void CCustomWindow::resizeEvent(QResizeEvent* e)
    {
        CWindow::resizeEvent(e);
    }

    QRect CCustomWindow::titleRect() const
    {
        return QRect(0, 0, width(), c_nTitleHeight);
    }

    int CCustomWindow::hitTestBorder(const QPoint& pt) const
    {
        const int b = 4;
        bool left   = pt.x() <= b;
        bool right  = pt.x() >= width() - b;
        bool top    = pt.y() <= b;
        bool bottom = pt.y() >= height() - b;

        if (top && left)    return 5;  // 左上
        if (top && right)   return 6;  // 右上
        if (bottom && left) return 7;  // 左下
        if (bottom && right)return 8;  // 右下
        if (top)            return 3;  // 上
        if (bottom)         return 4;  // 下
        if (left)           return 1;  // 左
        if (right)          return 2;  // 右
        return 0;
    }

    void CCustomWindow::mousePressEvent(QMouseEvent* e)
    {
        if (e->button() == Qt::LeftButton)
        {
            QPoint pt = e->pos();

            // 最大化状态下不缩放
            if (!m_bMaximized)
            {
                int dir = hitTestBorder(pt);
                if (dir > 0)
                {
                    m_nResizeDir = dir;
                    m_rtResizeStart = geometry();
                    m_ptResizeStartGlobal = e->globalPos();
                    grabMouse();
                    return;
                }
            }

            // 标题栏拖动
            if (titleRect().contains(pt))
            {
                // 最大化时不立即还原，等 mouseMoveEvent 真正拖动时再还原
                m_bDragging = true;
                m_bDragWasMaximized = m_bMaximized;
                m_ptDragStartGlobal = e->globalPos();
                m_ptDragStartGeo = frameGeometry().topLeft();
                grabMouse();
                return;
            }
        }
        CWindow::mousePressEvent(e);
    }

    void CCustomWindow::mouseMoveEvent(QMouseEvent* e)
    {
        if (m_bDragging)
        {
            QPoint offset = e->globalPos() - m_ptDragStartGlobal;
            if (offset.x() != 0 || offset.y() != 0)
            {
                // 最大化状态下首次拖动时还原窗口
                if (m_bDragWasMaximized)
                {
                    m_bDragWasMaximized = false;
                    double ratio = width() > 0 ? (double)m_ptDragStartGlobal.x() / (double)width() : 0.5;
                    setWindowNormal();
                    QRect normalGeo = geometry();
                    int newLeft = e->globalPos().x() - (int)(ratio * normalGeo.width());
                    move(newLeft, e->globalPos().y() - c_nTitleHeight / 2);
                    m_ptDragStartGeo = frameGeometry().topLeft();
                    m_ptDragStartGlobal = e->globalPos();
                }
                move(m_ptDragStartGeo + (e->globalPos() - m_ptDragStartGlobal));
            }
            return;
        }

        if (m_nResizeDir > 0)
        {
            QPoint delta = e->globalPos() - m_ptResizeStartGlobal;
            QRect rt = m_rtResizeStart;
            int minW = 400, minH = 300;

            switch (m_nResizeDir)
            {
            case 1: rt.setLeft(qMin(rt.left() + delta.x(), rt.right() - minW)); break;     // 左
            case 2: rt.setRight(qMax(rt.right() + delta.x(), rt.left() + minW)); break;     // 右
            case 3: rt.setTop(qMin(rt.top() + delta.y(), rt.bottom() - minH)); break;       // 上
            case 4: rt.setBottom(qMax(rt.bottom() + delta.y(), rt.top() + minH)); break;    // 下
            case 5: rt.setLeft(qMin(rt.left() + delta.x(), rt.right() - minW));
                     rt.setTop(qMin(rt.top() + delta.y(), rt.bottom() - minH)); break;      // 左上
            case 6: rt.setRight(qMax(rt.right() + delta.x(), rt.left() + minW));
                     rt.setTop(qMin(rt.top() + delta.y(), rt.bottom() - minH)); break;      // 右上
            case 7: rt.setLeft(qMin(rt.left() + delta.x(), rt.right() - minW));
                     rt.setBottom(qMax(rt.bottom() + delta.y(), rt.top() + minH)); break;   // 左下
            case 8: rt.setRight(qMax(rt.right() + delta.x(), rt.left() + minW));
                     rt.setBottom(qMax(rt.bottom() + delta.y(), rt.top() + minH)); break;   // 右下
            }
            setGeometry(rt);
            return;
        }

        // 鼠标悬停在边缘时更新光标
        if (!m_bMaximized)
        {
            int dir = hitTestBorder(e->pos());
            switch (dir)
            {
            case 1: case 2: setCursor(Qt::SizeHorCursor); break;
            case 3: case 4: setCursor(Qt::SizeVerCursor); break;
            case 5: case 8: setCursor(Qt::SizeFDiagCursor); break;
            case 6: case 7: setCursor(Qt::SizeBDiagCursor); break;
            default: unsetCursor(); break;
            }
        }

        CWindow::mouseMoveEvent(e);
    }

    void CCustomWindow::mouseReleaseEvent(QMouseEvent* e)
    {
        if (m_bDragging || m_nResizeDir > 0)
        {
            m_bDragging = false;
            m_nResizeDir = 0;
            releaseMouse();
            return;
        }
        CWindow::mouseReleaseEvent(e);
    }

    void CCustomWindow::mouseDoubleClickEvent(QMouseEvent* e)
    {
        if (e->button() == Qt::LeftButton && titleRect().contains(e->pos()))
        {
            m_bDragging = false;
            m_nResizeDir = 0;
            toggleMaximized();
            return;
        }
        CWindow::mouseDoubleClickEvent(e);
    }

    bool CCustomWindow::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        case EVT_PUSH_BUTTON_CLICKED:
            return handleButtonClicked(nSenderID, uIntParam, qsParam, pParam);

        default:
            return CWindow::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
        }
    }

    bool CCustomWindow::handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam)
    {
        switch (nSenderID)
         {
         case ID_BTN_WINDOW_MINIMIZE:
             setWindowMinimized();
             return true;

         case ID_BTN_WINDOW_MAXIMIZE:
             toggleMaximized();
             return true;

         case ID_BTN_WINDOW_CLOSE:
             exitWindow();
             return true;

         case ID_BTN_WINDOW_THEME_CHANGE_BW:
             themeChangedBW();
             return true;

         default:
             return false;
         }
    }

    void CCustomWindow::setWindowNormal()
    {
        showInRect(m_rtNormal);

        TK_NULL(m_pSystemButtonBar);
        m_pSystemButtonBar->setMaximized(false);
    }

    void CCustomWindow::setWindowMaximized()
    {
        showInScreen(currentScreen());

        TK_NULL(m_pSystemButtonBar);
        m_pSystemButtonBar->setMaximized(true);
    }

    void CCustomWindow::setWindowMinimized()
    {
        showMinimized();
    }

    void CCustomWindow::exitWindow()
    {
        close();
    }

    void CCustomWindow::toggleMaximized()
    {
        if (m_bMaximized)
        {
            setWindowNormal();
        }
        else
        {
            setWindowMaximized();
        }
    }

    void CCustomWindow::themeChangedBW()
    {
        EThemeMode eTheme = TK_THEME();

        if (!m_pThemeAnimationWidget)
        {
            QPoint centerPos = mapFromGlobal(QCursor::pos());
            m_pThemeAnimationWidget = new CThemeAnimationWidget(this);
            connect(m_pThemeAnimationWidget, &CThemeAnimationWidget::sigAnimationFinished, this, [=]() {
                m_pThemeAnimationWidget = nullptr;
                });
            m_pThemeAnimationWidget->move(0, 0);
            m_pThemeAnimationWidget->setOldWindowBackground(grab(rect()).toImage());

            if (MODE_ThemeDaytime == eTheme)
            {
                CThemeManager::instance()->setCurrentTheme(MODE_ThemeNighttime);
            }
            else
            {
                CThemeManager::instance()->setCurrentTheme(MODE_ThemeDaytime);
            }
            m_pThemeAnimationWidget->setNewWindowBackground(grab(rect()).toImage());
            m_pThemeAnimationWidget->setCenter(centerPos);
            double topLeftDis = distance(centerPos, QPoint(0, 0));
            double topRightDis = distance(centerPos, QPoint(width(), 0));
            double bottomLeftDis = distance(centerPos, QPoint(0, height()));
            double bottomRightDis = distance(centerPos, QPoint(width(), height()));
            QList<double> disList{ topLeftDis, topRightDis, bottomLeftDis, bottomRightDis };
            std::sort(disList.begin(), disList.end());
            m_pThemeAnimationWidget->setEndRadius(disList[3]);
            m_pThemeAnimationWidget->resize(width(), height());
            m_pThemeAnimationWidget->startAnimation(700);
            m_pThemeAnimationWidget->show();
        }
    }

    void CCustomWindow::resetLayout(QSize sz)
    {
        CWindow::resetLayout(sz);

        r_int32 nTop = 0;
        r_int32 nLeft = 0;

        if (nullptr != m_pSystemButtonBar)
        {
            nLeft = sz.width() - m_pSystemButtonBar->width();
            m_pSystemButtonBar->move(nLeft, nTop);
        }
    }
}