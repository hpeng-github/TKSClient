#include "CWindow.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CWindow                                                    */
    /************************************************************************/
    CWindow::CWindow(QWidget* parent /*= nullptr*/, Qt::WindowFlags flags /*= Qt::Window*/)
        : CEventWidgetT<QMainWindow>(parent, flags)
        , m_bShown(false)
    {
        setAttribute(Qt::WA_DeleteOnClose, false);
    }

    CWindow::~CWindow()
    {

    }

    bool CWindow::maximized() const
    {
        return isMaximized();
    }

    void CWindow::showInRect(QRect rect)
    {
        setGeometry(confirmRectInScreen(rect));
        showNormal();
    }

    void CWindow::showInScreen(r_int32 nScreenID)
    {
        r_int32 nScreenCount = qApp->screens().count();
        if (nScreenID > nScreenCount)
        {
            nScreenID = 0;
        }

        if (!isMaximized() || currentScreen() != nScreenID)
        {
            QRect rt = qApp->screens().at(nScreenID)->availableGeometry();
            rt = confirmRectInScreen(rt);
            showNormal();
            move(rt.x(), rt.y());
            showMaximized();
        }
    }

    void CWindow::setIcon(const QString& qsIcon)
    {
        m_qsIcon = qsIcon;
        setWindowIcon(QIcon(":/" + m_qsIcon));
    }

    void CWindow::setTitle(const QString& qsTitle)
    {
        setWindowTitle(qsTitle);
    }

    bool CWindow::shown() const
    {
        return m_bShown;
    }

    r_int32 CWindow::currentScreen() const
    {
        //需要对多个屏幕进行处理
        r_int32 screenIndex = 0;
        r_int32 screenCount = qApp->screens().count();
        if (screenCount > 1)
        {
            //找到当前鼠标所在屏幕
            QPoint pos = QCursor::pos();
            for (r_int32 i = 0; i < screenCount; ++i)
            {
                if (qApp->screens().at(i)->geometry().contains(pos))
                {
                    screenIndex = i;
                    break;
                }
            }
        }
        return screenIndex;
    }

    void CWindow::showEvent(QShowEvent* e)
    {
        Super::showEvent(e);

        m_bShown = true;
    }

    void CWindow::hideEvent(QHideEvent* e)
    {
        Super::hideEvent(e);

        m_bShown = false;
    }

    void CWindow::paintEvent(QPaintEvent* e)
    {
        Super::paintEvent(e);
    }

    void CWindow::resizeEvent(QResizeEvent* e)
    {
        Super::resizeEvent(e);

        resetLayout(e->size());
    }

    void CWindow::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        setWindowIcon(QIcon(":/" + m_qsIcon));

        QPalette palette = this->palette();
        palette.setBrush(QPalette::Window, TK_CLR(CLR_WindowBase));
        this->setPalette(palette);
    }

    void CWindow::scaleChanged()
    {
        setFont(TK_FNT(EThemeFont::FNT_Normal));
    }

    bool CWindow::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        //case EVT_MOUSE_TRANSPORT_MOVE:
        //case EVT_MOUSE_TRANSPORT_PRESS:
        //case EVT_MOUSE_TRANSPORT_RELEASE:
        //    return true;

        //case EVT_DOCK_GET_WINDOW_TITLE:
        //    {
        //        QString* ps = reinterpret_cast<QString*>(pParam);
        //        if (nullptr != ps)
        //        {
        //            *ps = windowTitle();
        //        }
        //    }
        //    return true;

        //case EVT_DOCK_GET_WINDOW_ICON:
        //    {
        //        QString* ps = reinterpret_cast<QString*>(pParam);
        //        if (nullptr != ps)
        //        {
        //            *ps = m_qsIcon;
        //        }
        //    }
        //    return true;

        //case EVT_GET_MAINWINDOW:
        //    {
        //        CBaseWindow** ppWindow = reinterpret_cast<CBaseWindow**>(pParam);
        //        if (nullptr != ppWindow)
        //        {
        //            *ppWindow = this;
        //        }
        //    }
        //    return true;

        //case EVT_DOCK_WIDGET_ACTIVATE_WINDOW:
        //    {
        //        activateWindow();
        //    }
        //    return true;

        default:
            return false;
        }
    }

    void CWindow::resetLayout(QSize sz)
    {

    }

    QRect CWindow::confirmRectInScreen(const QRect& rt, r_int32 nMagin /*= 0*/) const
    {
        QRect tempRect;
        QRect rtDefault;
        r_int32 nMaxSize = 0;
        tempRect.setX(rt.x() + nMagin);
        tempRect.setY(rt.y() + nMagin);
        tempRect.setWidth(rt.width() - 2 * nMagin);
        tempRect.setHeight(rt.height() - 2 * nMagin);
        for (r_int32 i = 0; i < qApp->screens().count(); ++i)
        {
            QRect rtScreen = qApp->screens().at(i)->availableGeometry();
            if (rtScreen.contains(tempRect))
            {
                // 如果rt完全在某一个屏内，则返回其本身。
                return rt;
            }

            QRect rtIntersect;
            rtIntersect = rtScreen.intersected(rt);

            r_int32 nIntersectSize = 0;
            if (rtIntersect.right() >= rtIntersect.left() && rtIntersect.bottom() >= rtIntersect.top())
            {
                nIntersectSize = rtIntersect.width() * rtIntersect.height();
            }

            if (-1 == i)
            {
                // 如果是第1屏，先保存rtDefault
                rtDefault = rtScreen;
                nMaxSize = nIntersectSize;
            }
            else
            {
                // 对于其它屏，判断是否和rt的交集更大，如果是则取交集更大的屏。
                if (nIntersectSize > nMaxSize)
                {
                    rtDefault = rtScreen;
                    nMaxSize = nIntersectSize;
                }
            }
        }

        // 如果rt不在任何一个屏内，则确保其在某一个屏内。
        r_int32 nWidth = qMin<r_int32>(rtDefault.width(), rt.width());
        r_int32 nHeight = qMin<r_int32>(rtDefault.height(), rt.height());
        r_int32 nX = rtDefault.x() + (rtDefault.width() - nWidth) / 2;
        r_int32 nY = rtDefault.y() + (rtDefault.height() - nHeight) / 2;
        QRect rtAdjusted(nX, nY, nWidth, nHeight);
        return rtAdjusted;
    }
}