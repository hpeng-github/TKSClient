#include "CFloatingPanel.h"

#include <iostream>

#include "IDockPanel.h"
#include "CDockArea.h"
#include "IDockManager.h"
#include "IDockableWidget.h"
#include "CDockOverlay.h"

#ifdef Q_OS_WIN
#include <windows.h>
#ifdef _MSC_VER
#pragma comment(lib, "User32.lib")
#endif
#endif
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
#include "linux/FloatingWidgetTitleBar.h"
#include <xcb/xcb.h>
#endif

namespace tkb
{
#ifdef Q_OS_WIN
#if 0 // set to 1 if you need this function for debugging
    /**
     * Just for debugging to convert windows message identifiers to strings
     */
    static const char* windowsMessageString(r_int32 nMessageID)
    {
        switch (nMessageID)
        {
        case 0: return "WM_NULL";
        case 1: return "WM_CREATE";
        case 2: return "WM_DESTROY";
        case 3: return "WM_MOVE";
        case 5: return "WM_SIZE";
        case 6: return "WM_ACTIVATE";
        case 7: return "WM_SETFOCUS";
        case 8: return "WM_KILLFOCUS";
        case 10: return "WM_ENABLE";
        case 11: return "WM_SETREDRAW";
        case 12: return "WM_SETTEXT";
        case 13: return "WM_GETTEXT";
        case 14: return "WM_GETTEXTLENGTH";
        case 15: return "WM_PAINT";
        case 16: return "WM_CLOSE";
        case 17: return "WM_QUERYENDSESSION";
        case 18: return "WM_QUIT";
        case 19: return "WM_QUERYOPEN";
        case 20: return "WM_ERASEBKGND";
        case 21: return "WM_SYSCOLORCHANGE";
        case 22: return "WM_ENDSESSION";
        case 24: return "WM_SHOWWINDOW";
        case 25: return "WM_CTLCOLOR";
        case 26: return "WM_WININICHANGE";
        case 27: return "WM_DEVMODECHANGE";
        case 28: return "WM_ACTIVATEAPP";
        case 29: return "WM_FONTCHANGE";
        case 30: return "WM_TIMECHANGE";
        case 31: return "WM_CANCELMODE";
        case 32: return "WM_SETCURSOR";
        case 33: return "WM_MOUSEACTIVATE";
        case 34: return "WM_CHILDACTIVATE";
        case 35: return "WM_QUEUESYNC";
        case 36: return "WM_GETMINMAXINFO";
        case 38: return "WM_PAINTICON";
        case 39: return "WM_ICONERASEBKGND";
        case 40: return "WM_NEXTDLGCTL";
        case 42: return "WM_SPOOLERSTATUS";
        case 43: return "WM_DRAWITEM";
        case 44: return "WM_MEASUREITEM";
        case 45: return "WM_DELETEITEM";
        case 46: return "WM_VKEYTOITEM";
        case 47: return "WM_CHARTOITEM";
        case 48: return "WM_SETFONT";
        case 49: return "WM_GETFONT";
        case 50: return "WM_SETHOTKEY";
        case 51: return "WM_GETHOTKEY";
        case 55: return "WM_QUERYDRAGICON";
        case 57: return "WM_COMPAREITEM";
        case 61: return "WM_GETOBJECT";
        case 65: return "WM_COMPACTING";
        case 68: return "WM_COMMNOTIFY";
        case 70: return "WM_WINDOWPOSCHANGING";
        case 71: return "WM_WINDOWPOSCHANGED";
        case 72: return "WM_POWER";
        case 73: return "WM_COPYGLOBALDATA";
        case 74: return "WM_COPYDATA";
        case 75: return "WM_CANCELJOURNAL";
        case 78: return "WM_NOTIFY";
        case 80: return "WM_INPUTLANGCHANGEREQUEST";
        case 81: return "WM_INPUTLANGCHANGE";
        case 82: return "WM_TCARD";
        case 83: return "WM_HELP";
        case 84: return "WM_USERCHANGED";
        case 85: return "WM_NOTIFYFORMAT";
        case 123: return "WM_CONTEXTMENU";
        case 124: return "WM_STYLECHANGING";
        case 125: return "WM_STYLECHANGED";
        case 126: return "WM_DISPLAYCHANGE";
        case 127: return "WM_GETICON";
        case 128: return "WM_SETICON";
        case 129: return "WM_NCCREATE";
        case 130: return "WM_NCDESTROY";
        case 131: return "WM_NCCALCSIZE";
        case 132: return "WM_NCHITTEST";
        case 133: return "WM_NCPAINT";
        case 134: return "WM_NCACTIVATE";
        case 135: return "WM_GETDLGCODE";
        case 136: return "WM_SYNCPAINT";
        case 160: return "WM_NCMOUSEMOVE";
        case 161: return "WM_NCLBUTTONDOWN";
        case 162: return "WM_NCLBUTTONUP";
        case 163: return "WM_NCLBUTTONDBLCLK";
        case 164: return "WM_NCRBUTTONDOWN";
        case 165: return "WM_NCRBUTTONUP";
        case 166: return "WM_NCRBUTTONDBLCLK";
        case 167: return "WM_NCMBUTTONDOWN";
        case 168: return "WM_NCMBUTTONUP";
        case 169: return "WM_NCMBUTTONDBLCLK";
        case 171: return "WM_NCXBUTTONDOWN";
        case 172: return "WM_NCXBUTTONUP";
        case 173: return "WM_NCXBUTTONDBLCLK";
        case 176: return "EM_GETSEL";
        case 177: return "EM_SETSEL";
        case 178: return "EM_GETRECT";
        case 179: return "EM_SETRECT";
        case 180: return "EM_SETRECTNP";
        case 181: return "EM_SCROLL";
        case 182: return "EM_LINESCROLL";
        case 183: return "EM_SCROLLCARET";
        case 185: return "EM_GETMODIFY";
        case 187: return "EM_SETMODIFY";
        case 188: return "EM_GETLINECOUNT";
        case 189: return "EM_LINEINDEX";
        case 190: return "EM_SETHANDLE";
        case 191: return "EM_GETHANDLE";
        case 192: return "EM_GETTHUMB";
        case 193: return "EM_LINELENGTH";
        case 194: return "EM_REPLACESEL";
        case 195: return "EM_SETFONT";
        case 196: return "EM_GETLINE";
        case 197: return "EM_LIMITTEXT / EM_SETLIMITTEXT";
        case 198: return "EM_CANUNDO";
        case 199: return "EM_UNDO";
        case 200: return "EM_FMTLINES";
        case 201: return "EM_LINEFROMCHAR";
        case 202: return "EM_SETWORDBREAK";
        case 203: return "EM_SETTABSTOPS";
        case 204: return "EM_SETPASSWORDCHAR";
        case 205: return "EM_EMPTYUNDOBUFFER";
        case 206: return "EM_GETFIRSTVISIBLELINE";
        case 207: return "EM_SETREADONLY";
        case 209: return "EM_SETWORDBREAKPROC / EM_GETWORDBREAKPROC";
        case 210: return "EM_GETPASSWORDCHAR";
        case 211: return "EM_SETMARGINS";
        case 212: return "EM_GETMARGINS";
        case 213: return "EM_GETLIMITTEXT";
        case 214: return "EM_POSFROMCHAR";
        case 215: return "EM_CHARFROMPOS";
        case 216: return "EM_SETIMESTATUS";
        case 217: return "EM_GETIMESTATUS";
        case 224: return "SBM_SETPOS";
        case 225: return "SBM_GETPOS";
        case 226: return "SBM_SETRANGE";
        case 227: return "SBM_GETRANGE";
        case 228: return "SBM_ENABLE_ARROWS";
        case 230: return "SBM_SETRANGEREDRAW";
        case 233: return "SBM_SETSCROLLINFO";
        case 234: return "SBM_GETSCROLLINFO";
        case 235: return "SBM_GETSCROLLBARINFO";
        case 240: return "BM_GETCHECK";
        case 241: return "BM_SETCHECK";
        case 242: return "BM_GETSTATE";
        case 243: return "BM_SETSTATE";
        case 244: return "BM_SETSTYLE";
        case 245: return "BM_CLICK";
        case 246: return "BM_GETIMAGE";
        case 247: return "BM_SETIMAGE";
        case 248: return "BM_SETDONTCLICK";
        case 255: return "WM_INPUT";
        case 256: return "WM_KEYDOWN";
        case 257: return "WM_KEYUP";
        case 258: return "WM_CHAR";
        case 259: return "WM_DEADCHAR";
        case 260: return "WM_SYSKEYDOWN";
        case 261: return "WM_SYSKEYUP";
        case 262: return "WM_SYSCHAR";
        case 263: return "WM_SYSDEADCHAR";
        case 265: return "WM_UNICHAR / WM_WNT_CONVERTREQUESTEX";
        case 266: return "WM_CONVERTREQUEST";
        case 267: return "WM_CONVERTRESULT";
        case 268: return "WM_INTERIM";
        case 269: return "WM_IME_STARTCOMPOSITION";
        case 270: return "WM_IME_ENDCOMPOSITION";
        case 272: return "WM_INITDIALOG";
        case 273: return "WM_COMMAND";
        case 274: return "WM_SYSCOMMAND";
        case 275: return "WM_TIMER";
        case 276: return "WM_HSCROLL";
        case 277: return "WM_VSCROLL";
        case 278: return "WM_INITMENU";
        case 279: return "WM_INITMENUPOPUP";
        case 280: return "WM_SYSTIMER";
        case 287: return "WM_MENUSELECT";
        case 288: return "WM_MENUCHAR";
        case 289: return "WM_ENTERIDLE";
        case 290: return "WM_MENURBUTTONUP";
        case 291: return "WM_MENUDRAG";
        case 292: return "WM_MENUGETOBJECT";
        case 293: return "WM_UNINITMENUPOPUP";
        case 294: return "WM_MENUCOMMAND";
        case 295: return "WM_CHANGEUISTATE";
        case 296: return "WM_UPDATEUISTATE";
        case 297: return "WM_QUERYUISTATE";
        case 306: return "WM_CTLCOLORMSGBOX";
        case 307: return "WM_CTLCOLOREDIT";
        case 308: return "WM_CTLCOLORLISTBOX";
        case 309: return "WM_CTLCOLORBTN";
        case 310: return "WM_CTLCOLORDLG";
        case 311: return "WM_CTLCOLORSCROLLBAR";
        case 312: return "WM_CTLCOLORSTATIC";
        case 512: return "WM_MOUSEMOVE";
        case 513: return "WM_LBUTTONDOWN";
        case 514: return "WM_LBUTTONUP";
        case 515: return "WM_LBUTTONDBLCLK";
        case 516: return "WM_RBUTTONDOWN";
        case 517: return "WM_RBUTTONUP";
        case 518: return "WM_RBUTTONDBLCLK";
        case 519: return "WM_MBUTTONDOWN";
        case 520: return "WM_MBUTTONUP";
        case 521: return "WM_MBUTTONDBLCLK";
        case 522: return "WM_MOUSEWHEEL";
        case 523: return "WM_XBUTTONDOWN";
        case 524: return "WM_XBUTTONUP";
        case 525: return "WM_XBUTTONDBLCLK";
        case 528: return "WM_PARENTNOTIFY";
        case 529: return "WM_ENTERMENULOOP";
        case 530: return "WM_EXITMENULOOP";
        case 531: return "WM_NEXTMENU";
        case 532: return "WM_SIZING";
        case 533: return "WM_CAPTURECHANGED";
        case 534: return "WM_MOVING";
        case 536: return "WM_POWERBROADCAST";
        case 537: return "WM_DEVICECHANGE";
        case 544: return "WM_MDICREATE";
        case 545: return "WM_MDIDESTROY";
        case 546: return "WM_MDIACTIVATE";
        case 547: return "WM_MDIRESTORE";
        case 548: return "WM_MDINEXT";
        case 549: return "WM_MDIMAXIMIZE";
        case 550: return "WM_MDITILE";
        case 551: return "WM_MDICASCADE";
        case 552: return "WM_MDIICONARRANGE";
        case 553: return "WM_MDIGETACTIVE";
        case 560: return "WM_MDISETMENU";
        case 561: return "WM_ENTERSIZEMOVE";
        case 562: return "WM_EXITSIZEMOVE";
        case 563: return "WM_DROPFILES";
        case 564: return "WM_MDIREFRESHMENU";
        case 640: return "WM_IME_REPORT";
        case 641: return "WM_IME_SETCONTEXT";
        case 642: return "WM_IME_NOTIFY";
        case 643: return "WM_IME_CONTROL";
        case 644: return "WM_IME_COMPOSITIONFULL";
        case 645: return "WM_IME_SELECT";
        case 646: return "WM_IME_CHAR";
        case 648: return "WM_IME_REQUEST";
        case 656: return "WM_IME_KEYDOWN";
        case 657: return "WM_IME_KEYUP";
        case 672: return "WM_NCMOUSEHOVER";
        case 673: return "WM_MOUSEHOVER";
        case 674: return "WM_NCMOUSELEAVE";
        case 675: return "WM_MOUSELEAVE";
        case 768: return "WM_CUT";
        case 769: return "WM_COPY";
        case 770: return "WM_PASTE";
        case 771: return "WM_CLEAR";
        case 772: return "WM_UNDO";
        case 773: return "WM_RENDERFORMAT";
        case 774: return "WM_RENDERALLFORMATS";
        case 775: return "WM_DESTROYCLIPBOARD";
        case 776: return "WM_DRAWCLIPBOARD";
        case 777: return "WM_PAINTCLIPBOARD";
        case 778: return "WM_VSCROLLCLIPBOARD";
        case 779: return "WM_SIZECLIPBOARD";
        case 780: return "WM_ASKCBFORMATNAME";
        case 781: return "WM_CHANGECBCHAIN";
        case 782: return "WM_HSCROLLCLIPBOARD";
        case 783: return "WM_QUERYNEWPALETTE";
        case 784: return "WM_PALETTEISCHANGING";
        case 785: return "WM_PALETTECHANGED";
        case 786: return "WM_HOTKEY";
        case 791: return "WM_PRINT";
        case 792: return "WM_PRINTCLIENT";
        case 793: return "WM_APPCOMMAND";
        case 856: return "WM_HANDHELDFIRST";
        case 863: return "WM_HANDHELDLAST";
        case 864: return "WM_AFXFIRST";
        case 895: return "WM_AFXLAST";
        case 896: return "WM_PENWINFIRST";
        case 897: return "WM_RCRESULT";
        case 898: return "WM_HOOKRCRESULT";
        case 899: return "WM_GLOBALRCCHANGE / WM_PENMISCINFO";
        case 900: return "WM_SKB";
        case 901: return "WM_HEDITCTL / WM_PENCTL";
        case 902: return "WM_PENMISC";
        case 903: return "WM_CTLINIT";
        case 904: return "WM_PENEVENT";
        case 911: return "WM_PENWINLAST";
        default:
            return "unknown WM_ message";
        }

        return "unknown WM_ message";
    }
#endif
#endif

    static r_uint32 zOrderCounter = 0;
    /************************************************************************/
    /* class CFloatingPanelPrivate                                  */
    /************************************************************************/
    class CFloatingPanelPrivate
    {
    public:
        CFloatingPanelPrivate(CFloatingPanel* _this)
            : impl(_this)
            , m_pDockPanel(nullptr)
            , m_pDropPanel(nullptr)
            , m_pDockManager(nullptr)
            , m_pSingleDockContainer(nullptr)
            , m_bHiding(false)
            , m_bAutoHideChildren(true)
            , m_zOrderIndex(++zOrderCounter)
            , m_draggingState(Drag_Inactive)
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
            , m_pMouseEventHandler(nullptr)
            , m_pTitleBar(nullptr)
            , m_bResizing = false
            , m_bMousePressed = false
#endif
        {

        }


        void titleMouseReleaseEvent()
        {
            setState(Drag_Inactive);
            if (!m_pDropPanel)
            {
                return;
            }

            if (m_pDockManager->dockAreaOverlay()->dropAreaUnderCursor() != Area_Default
                || m_pDockManager->areaOverlay()->dropAreaUnderCursor() != Area_Default)
            {
                CDockOverlay* pOverlay = m_pDockManager->areaOverlay();
                if (!pOverlay->dropOverlayRect().isValid())
                {
                    pOverlay = m_pDockManager->dockAreaOverlay();
                }

                // Do not resize if we drop into an autohide sidebar area to preserve
                // the dock area size for the initial size of the auto hide area
                if (!isSideBarArea(pOverlay->dropAreaUnderCursor()))
                {
                    // Resize the floating widget to the size of the highlighted drop area
                    // rectangle
                    QRect rt = pOverlay->dropOverlayRect();
                    r_int32 nFrameWidth = (impl->frameSize().width() - impl->rect().width()) / 2;
                    r_int32 nTitleBarHeight = impl->frameSize().height() - impl->rect().height() - nFrameWidth;
                    if (rt.isValid())
                    {
                        QPoint ptTopLeft = pOverlay->mapToGlobal(rt.topLeft());
                        ptTopLeft.ry() += nTitleBarHeight;
                        impl->setGeometry(
                            QRect(ptTopLeft,
                                QSize(rt.width(), rt.height() - nTitleBarHeight)));
                        QApplication::processEvents();
                    }
                }
                m_pDropPanel->dropFloatingWidget(impl, QCursor::pos());
            }

            m_pDockManager->areaOverlay()->hideOverlay();
            m_pDockManager->dockAreaOverlay()->hideOverlay();
        }

        void updateDropOverlays(const QPoint& ptGlobal)
        {
            if (!impl->isVisible() || !m_pDockManager)
            {
                return;
            }

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
            // Prevent display of drop overlays and docking as long as a model dialog
            // is active
            if (qApp->activeModalWidget())
            {
                return;
            }
#endif

            const QList<IDockPanel*> panels = m_pDockManager->dockContainers();
            IDockPanel* pTopPanel = nullptr;
            for (IDockPanel* pDockPanel : panels)
            {
                if (!pDockPanel->isVisible())
                {
                    continue;
                }

                if (m_pDockPanel == pDockPanel)
                {
                    continue;
                }

                QPoint ptMapped = pDockPanel->mapFromGlobal(ptGlobal);
                if (pDockPanel->rect().contains(ptMapped))
                {
                    if (!pTopPanel || pDockPanel->isInFrontOf(pTopPanel))
                    {
                        pTopPanel = pDockPanel;
                    }
                }
            }

            m_pDropPanel = pTopPanel;
            CDockOverlay* pContainerOverlay = m_pDockManager->areaOverlay();
            CDockOverlay* pDockAreaOverlay = m_pDockManager->dockAreaOverlay();

            if (!pTopPanel)
            {
                pContainerOverlay->hideOverlay();
                pDockAreaOverlay->hideOverlay();
                return;
            }

            r_int32 bVisibleDockAreas = pTopPanel->visibleDockAreaCount();
            EDockAreaStates allowedContainerAreas = (bVisibleDockAreas > 1) ? Area_Outer : Area_All;
            CDockArea* pDockArea = pTopPanel->dockAreaAt(ptGlobal);
            // If the dock container contains only one single pDockArea, then we need
            // to respect the allowed areas - only the center area is relevant here because
            // all other allowed areas are from the container
            if (bVisibleDockAreas == 1 && pDockArea)
            {
                allowedContainerAreas.setFlag(Area_Center, pDockArea->allowedAreas().testFlag(Area_Center));
            }

            if (m_pDockPanel->features().testFlag(Feat_Pinnable))
            {
                allowedContainerAreas |= Area_AutoHide;
            }

            pContainerOverlay->setAllowedAreas(allowedContainerAreas);

            EDockAreaState containerArea = pContainerOverlay->showOverlay(pTopPanel);
            pContainerOverlay->enableDropPreview(containerArea != Area_Default);
            if (pDockArea && pDockArea->isVisible() && bVisibleDockAreas > 0)
            {
                pDockAreaOverlay->enableDropPreview(true);
                pDockAreaOverlay->setAllowedAreas((bVisibleDockAreas == 1) ? Area_NoDock : pDockArea->allowedAreas());
                EDockAreaState area = pDockAreaOverlay->showOverlay(pDockArea);

                // A Area_Center for the dockAreaOverlay() indicates that
                // the mouse is in the title bar. If the containerArea is valid
                // then we ignore the dock area of the dockAreaOverlay() and disable
                // the drop preview
                if ((area == Area_Center)
                    && (containerArea != Area_Default))
                {
                    pDockAreaOverlay->enableDropPreview(false);
                    pContainerOverlay->enableDropPreview(true);
                }
                else
                {
                    pContainerOverlay->enableDropPreview(Area_Default == area);
                }
            }
            else
            {
                pDockAreaOverlay->hideOverlay();
            }
        }

        bool isState(EDragState eStateID) const
        {
            return eStateID == m_draggingState;
        }

        void setState(EDragState eStateID)
        {
            if (m_draggingState == eStateID)
            {
                return;
            }

            m_draggingState = eStateID;
            if (Drag_WidgetDragging == m_draggingState)
            {
                qApp->postEvent(impl, new QEvent((QEvent::Type)FloatingWidgetDragStartEvent));
            }
        }

        void setWindowTitle(const QString& qsText)
        {
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
            if (m_pTitleBar)
            {
                m_pTitleBar->setTitle(qsText);
            }
#endif
            impl->setWindowTitle(qsText);
        }

        void reflectCurrentWidget(IDockableWidget* pCurrentWidget)
        {
            // reflect pCurrentWidget's title if configured to do so, otherwise display application name as window title
            if (CDockConfig::testAttribute(Attr_FloatTitle))
            {
                setWindowTitle(pCurrentWidget->windowTitle());
            }
            else
            {
                setWindowTitle(floatingContainersTitle());
            }

            // reflect pCurrentWidget's icon if configured to do so, otherwise display application icon as window icon
            QIcon currentWidgetIcon = pCurrentWidget->icon();
            if (CDockConfig::testAttribute(Attr_FloatIcon)
                && !currentWidgetIcon.isNull())
            {
                impl->setWindowIcon(pCurrentWidget->icon());
            }
            else
            {
                impl->setWindowIcon(QApplication::windowIcon());
            }
        }

        void handleEscapeKey()
        {
            setState(Drag_Inactive);
            m_pDockManager->areaOverlay()->hideOverlay();
            m_pDockManager->dockAreaOverlay()->hideOverlay();
        }

        static QString floatingContainersTitle()
        {
            return IDockManager::floatingContainersTitle();
        }

        CFloatingPanel*               impl;
        bool                                  m_bHiding;
        bool                                  m_bAutoHideChildren;
        QPoint                                m_ptDragStart;
        QPoint                                m_ptDragStartMousePosition;
        EDragState                            m_draggingState;
        IDockPanel*                           m_pDockPanel;
        IDockPanel*                           m_pDropPanel;
        CDockArea*                       m_pSingleDockContainer;
        r_uint32                          m_zOrderIndex;
        QPointer<IDockManager>              m_pDockManager;
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        bool                                  m_bResizing;
        bool                                  m_bMousePressed;
        QWidget*                              m_pMouseEventHandler;
        CFloatingWidgetTitleBar*              m_pTitleBar;
#endif
    };
    // class CFloatingPanelPrivate


    /************************************************************************/
    /* class CFloatingPanel                                         */
    /************************************************************************/
    CFloatingPanel::CFloatingPanel(IDockManager* pDockManager)
        : Super(pDockManager)
    {
        impl = boost::make_shared<CFloatingPanelPrivate>(this);
        impl->m_pDockManager = pDockManager;
        impl->m_pDockPanel = new IDockPanel(pDockManager, this);
        connect(impl->m_pDockPanel, SIGNAL(sigDockAreasAdded()), this,
            SLOT(slotDockAreasAddedOrRemoved()));
        connect(impl->m_pDockPanel, SIGNAL(sigDockAreasRemoved()), this,
            SLOT(slotDockAreasAddedOrRemoved()));

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        QDockWidget::setWidget(impl->m_pDockPanel);
        QDockWidget::slotSetFloating(true);
        QDockWidget::setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);

        bool bNativeWindow = true;
        QByteArray env = qgetenv("ADS_UseNativeTitle").toUpper();
        if (env == "1")
        {
            bNativeWindow = true;
        }
        else if (env == "0")
        {
            bNativeWindow = false;
        }
        else if (CDockConfig::testAttribute(Attr_FloatNativeTitle))
        {
            bNativeWindow = true;
        }
        else if (CDockConfig::testAttribute(Attr_FloatQWidgetTitle))
        {
            bNativeWindow = false;
        }
        else
        {
            // KDE doesn't seem to fire MoveEvents while moving windows, so for now no native titlebar for everything using KWin.
            QString qsWindowManager = windowManager().toUpper().split(" ")[0];
            bNativeWindow = qsWindowManager != "KWIN";
        }

        if (bNativeWindow)
        {
            // Native windows do not work if wayland is used. Ubuntu 22.04 uses wayland by default. To use
            // native windows, switch to Xorg
            QString qsXdgSessionType = qgetenv("XDG_SESSION_TYPE").toLower();
            if ("wayland" == qsXdgSessionType)
            {
                bNativeWindow = false;
            }
        }

        if (bNativeWindow)
        {
            setTitleBarWidget(new QWidget());
            setWindowFlags(Qt::Window | Qt::WindowMaximizeButtonHint | Qt::CustomizeWindowHint | Qt::WindowCloseButtonHint);
        }
        else
        {
            impl->m_pTitleBar = new CFloatingWidgetTitleBar(this);
            setTitleBarWidget(impl->m_pTitleBar);
            setWindowFlags(Qt::Window | Qt::WindowMinMaxButtonsHint | Qt::FramelessWindowHint);
            impl->m_pTitleBar->enableCloseButton(isClosable());
            connect(impl->m_pTitleBar, SIGNAL(sigCloseRequested()), SLOT(close()));
            connect(impl->m_pTitleBar, &CFloatingWidgetTitleBar::maximizeRequested, this, &CFloatingPanel::slotMaximizeRequest);
        }
#else
        setWindowFlags(Qt::Window | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint);
        QBoxLayout* layout = new QBoxLayout(QBoxLayout::TopToBottom);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        setLayout(layout);
        layout->addWidget(impl->m_pDockPanel);
#endif

        pDockManager->registerFloatingWidget(this);
    }

    CFloatingPanel::CFloatingPanel(CDockArea* pDockArea)
        : CFloatingPanel(pDockArea->dockManager())
    {
        impl->m_pDockPanel->addDockArea(pDockArea);

        IDockableWidget* pTopLevelDockWidget = topLevelDockWidget();
        if (pTopLevelDockWidget)
        {
            pTopLevelDockWidget->emitTopLevelChanged(true);
        }

        impl->m_pDockManager->notifyWidgetOrAreaRelocation(pDockArea);
    }

    CFloatingPanel::CFloatingPanel(IDockableWidget* pDockWidget) :
        CFloatingPanel(pDockWidget->dockManager())
    {
        impl->m_pDockPanel->addDockWidget(Area_Center, pDockWidget);
        IDockableWidget* pTopLevelDockWidget = topLevelDockWidget();
        if (pTopLevelDockWidget)
        {
            pTopLevelDockWidget->emitTopLevelChanged(true);
        }

        impl->m_pDockManager->notifyWidgetOrAreaRelocation(pDockWidget);
    }

    CFloatingPanel::~CFloatingPanel()
    {
        if (impl->m_pDockManager)
        {
            impl->m_pDockManager->removeFloatingWidget(this);
        }
    }

    IDockPanel* CFloatingPanel::dockPanel() const
    {
        return impl->m_pDockPanel;
    }

    void CFloatingPanel::changeEvent(QEvent* e)
    {
        Super::changeEvent(e);
        switch (e->type())
        {
        case QEvent::ActivationChange:
            {
                if (isActiveWindow())
                {
                    impl->m_zOrderIndex = ++zOrderCounter;

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
                    if (impl->DraggingState == Drag_WidgetDragging)
                    {
                        impl->titleMouseReleaseEvent();
                        impl->DraggingState = Drag_Inactive;
                    }
#endif
                }
            }
            break;

        case QEvent::WindowStateChange:
            {
                // If the IDockManager window is restored from minimized on Windows
                // then the FloatingWidgets are not properly restored to maximized but
                // to normal state.
                // We simply check here, if the pFloatingWidget was maximized before
                // and if the IDockManager is just leaving the minimized state. In this
                // case, we restore the maximized state of this floating widget
                if (impl->m_pDockManager->isLeavingMinimizedState())
                {
                    QWindowStateChangeEvent* ec = static_cast<QWindowStateChangeEvent*>(e);
                    if (ec->oldState().testFlag(Qt::WindowMaximized))
                    {
                        showMaximized();
                    }
                }
            }
            break;

        default:
            break; // do nothing
        }
    }


#ifdef Q_OS_WIN
#if (QT_VERSION < QT_VERSION_CHECK(6, 0, 0))
    bool CFloatingPanel::nativeEvent(const QByteArray& eventType, void* message, long* result)
#else
    bool CFloatingPanel::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
#endif
    {
        QWidget::nativeEvent(eventType, message, result);
        MSG* msg = static_cast<MSG*>(message);
        switch (msg->message)
        {
        case WM_MOVING:
            {
                if (impl->isState(Drag_WidgetDragging))
                {
                    impl->updateDropOverlays(QCursor::pos());
                }
            }
            break;

        case WM_NCLBUTTONDOWN:
            if (msg->wParam == HTCAPTION && impl->isState(Drag_Inactive))
            {
                TK_PRINT("CFloatingPanel::nativeEvent WM_NCLBUTTONDOWN");
                impl->m_ptDragStart = pos();
                impl->setState(Drag_MousePressed);
            }
            break;

        case WM_NCLBUTTONDBLCLK:
            impl->setState(Drag_Inactive);
            break;

        case WM_ENTERSIZEMOVE:
            if (impl->isState(Drag_MousePressed))
            {
                TK_PRINT("CFloatingPanel::nativeEvent WM_ENTERSIZEMOVE");
                impl->setState(Drag_WidgetDragging);
                impl->updateDropOverlays(QCursor::pos());
            }
            break;

        case WM_EXITSIZEMOVE:
            if (impl->isState(Drag_WidgetDragging))
            {
                TK_PRINT("CFloatingPanel::nativeEvent WM_EXITSIZEMOVE");
                if (GetAsyncKeyState(VK_ESCAPE) & 0x8000)
                {
                    impl->handleEscapeKey();
                }
                else
                {
                    impl->titleMouseReleaseEvent();
                }
            }
            break;
        }
        return false;
    }
#endif

    void CFloatingPanel::closeEvent(QCloseEvent* e)
    {
        TK_PRINT("CFloatingPanel closeEvent");
        impl->setState(Drag_Inactive);
        e->ignore();
        if (!isClosable())
        {
            return;
        }

        bool bHasOpenDockWidgets = false;
        for (IDockableWidget* pDockWidget : impl->m_pDockPanel->openedDockWidgets())
        {
            if (pDockWidget->features().testFlag(Feat_DeleteOnClose)
                || pDockWidget->features().testFlag(Feat_CustomClose))
            {
                bool bClosed = pDockWidget->closeDockWidgetInternal();
                if (!bClosed)
                {
                    bHasOpenDockWidgets = true;
                }
            }
            else
            {
                pDockWidget->slotToggleView(false);
            }
        }

        if (bHasOpenDockWidgets)
        {
            return;
        }

        // In Qt version after 5.9.2 there seems to be a bug that causes the
        // QWidget::event() function to not receive any NonClientArea mouse
        // events anymore after a close/show cycle. The bug is reported here:
        // https://bugreports.qt.io/browse/QTBUG-73295
        // The following code is a workaround for Qt versions > 5.9.2 that seems
        // to work
        // Starting from Qt version 5.12.2 this seems to work again. But
        // now the QEvent::NonClientAreaMouseButtonPress function returns always
        // Qt::RightButton even if the left button was pressed
        hide();
    }

    void CFloatingPanel::hideEvent(QHideEvent* e)
    {
        Super::hideEvent(e);
        if (e->spontaneous())
        {
            return;
        }

        // Prevent toogleView() events during restore state
        if (impl->m_pDockManager->isRestoringState())
        {
            return;
        }

        if (impl->m_bAutoHideChildren)
        {
            impl->m_bHiding = true;
            for (CDockArea* pDockArea : impl->m_pDockPanel->openedDockAreas())
            {
                for (IDockableWidget* pDockWidget : pDockArea->openedDockWidgets())
                {
                    pDockWidget->slotToggleView(false);
                }
            }
            impl->m_bHiding = false;
        }
    }

    void CFloatingPanel::showEvent(QShowEvent* e)
    {
        Super::showEvent(e);
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        if (CDockConfig::testAttribute(Attr_FocusHighlight))
        {
            window()->activateWindow();
        }
#endif
    }

    void CFloatingPanel::startFloating(const QPoint& ptDragStartMouse, const QSize& size, EDragState dragState, QWidget* pMouseEventHandler)
    {
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        if (!isMaximized())
        {
            resize(size);
            impl->m_ptDragStartMousePosition = ptDragStartMouse;
        }
        impl->setState(dragState);
        if (Drag_WidgetDragging == dragState)
        {
            impl->pMouseEventHandler = pMouseEventHandler;
            if (impl->pMouseEventHandler)
            {
                impl->pMouseEventHandler->grabMouse();
            }
        }

        if (!isMaximized())
        {
            moveFloating();
        }
        show();
#else
        Q_UNUSED(pMouseEventHandler)
            resize(size);
        impl->m_ptDragStartMousePosition = ptDragStartMouse;
        impl->setState(dragState);
        moveFloating();
        show();
#endif
    }

    void CFloatingPanel::startDragging(const QPoint& ptDragStartMouse, const QSize& size, QWidget* pMouseEventHandler)
    {
        startFloating(ptDragStartMouse, size, Drag_WidgetDragging, pMouseEventHandler);
    }

    void CFloatingPanel::initFloatingGeometry(const QPoint& ptDragStartMouse, const QSize& size)
    {
        startFloating(ptDragStartMouse, size, Drag_Inactive, nullptr);
    }

    void CFloatingPanel::moveFloating()
    {
        r_int32 nBorderSize = (frameSize().width() - size().width()) / 2;
        const QPoint ptMoveToPos = QCursor::pos() - impl->m_ptDragStartMousePosition
            - QPoint(nBorderSize, 0);
        move(ptMoveToPos);
        switch (impl->m_draggingState)
        {
        case Drag_MousePressed:
            impl->setState(Drag_WidgetDragging);
            impl->updateDropOverlays(QCursor::pos());
            break;

        case Drag_WidgetDragging:
            impl->updateDropOverlays(QCursor::pos());
#ifdef Q_OS_MACOS
            // In OSX when hiding the pDockAreaOverlay the application would set
            // the main window as the active window for some reason. This fixes
            // that by resetting the active window to the floating widget after
            // updating the overlays.
            activateWindow();
#endif
            break;
        default:
            break;
        }
    }

    bool CFloatingPanel::isClosable() const
    {
        return impl->m_pDockPanel->features().testFlag(Feat_Closable);
    }

    void CFloatingPanel::slotDockAreasAddedOrRemoved()
    {
        TK_PRINT("CFloatingPanel::slotDockAreasAddedOrRemoved()");
        CDockArea* pTopLevelDockContainer = impl->m_pDockPanel->topLevelDockArea();
        if (pTopLevelDockContainer)
        {
            impl->m_pSingleDockContainer = pTopLevelDockContainer;
            IDockableWidget* pCurrentWidget = impl->m_pSingleDockContainer->currentDockWidget();
            impl->reflectCurrentWidget(pCurrentWidget);
            connect(impl->m_pSingleDockContainer, SIGNAL(sigCurrentChanged(r_int32)), this, SLOT(slotDockAreaCurrentChanged(r_int32)));
        }
        else
        {
            if (impl->m_pSingleDockContainer)
            {
                disconnect(impl->m_pSingleDockContainer, SIGNAL(sigCurrentChanged(r_int32)), this, SLOT(slotDockAreaCurrentChanged(r_int32)));
                impl->m_pSingleDockContainer = nullptr;
            }
            impl->setWindowTitle(impl->floatingContainersTitle());
            setWindowIcon(QApplication::windowIcon());
        }
    }

    void CFloatingPanel::updateWindowTitle()
    {
        // If this floating container will be hidden, then updating the window
        // tile is not required anymore
        if (impl->m_bHiding)
        {
            return;
        }


        CDockArea* pTopLevelDockContainer = impl->m_pDockPanel->topLevelDockArea();
        if (pTopLevelDockContainer)
        {
            IDockableWidget* pCurrentWidget = pTopLevelDockContainer->currentDockWidget();
            if (pCurrentWidget)
            {
                impl->reflectCurrentWidget(pCurrentWidget);
            }
        }
        else
        {
            impl->setWindowTitle(impl->floatingContainersTitle());
            setWindowIcon(QApplication::windowIcon());
        }
    }

    void CFloatingPanel::slotDockAreaCurrentChanged(r_int32 nIndex)
    {
        Q_UNUSED(nIndex);
        IDockableWidget* pCurrentWidget = impl->m_pSingleDockContainer->currentDockWidget();
        impl->reflectCurrentWidget(pCurrentWidget);
    }

    bool CFloatingPanel::restoreState(CDockingStateReader& stream, bool bTesting)
    {
        if (!impl->m_pDockPanel->restoreState(stream, bTesting))
        {
            return false;
        }
        slotDockAreasAddedOrRemoved();
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        if (impl->m_pTitleBar)
        {
            impl->m_pTitleBar->setMaximizedIcon(windowState() == Qt::WindowMaximized);
        }
#endif
        return true;
    }

    bool CFloatingPanel::hasTopLevelDockWidget() const
    {
        return impl->m_pDockPanel->hasTopLevelDockWidget();
    }

    IDockableWidget* CFloatingPanel::topLevelDockWidget() const
    {
        return impl->m_pDockPanel->topLevelDockWidget();
    }

    QList<IDockableWidget*> CFloatingPanel::dockWidgets() const
    {
        return impl->m_pDockPanel->dockWidgets();
    }

    void CFloatingPanel::hideAndDeleteLater()
    {
        // pWidget has been redocked, so it must be hidden right way (see 
        // https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System/issues/351)
        // but m_bAutoHideChildren must be set to false because "this" still contains
        // dock widgets that shall not be toggled hidden.
        impl->m_bAutoHideChildren = false;
        hide();
        deleteLater();
        if (impl->m_pDockManager)
        {
            impl->m_pDockManager->removeFloatingWidget(this);
            impl->m_pDockManager->removeDockContainer(this->dockPanel());
        }
    }

    void CFloatingPanel::finishDragging()
    {
        TK_PRINT("CFloatingPanel::finishDragging");
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        setWindowOpacity(1);
        activateWindow();
        if (impl->pMouseEventHandler)
        {
            impl->pMouseEventHandler->releaseMouse();
            impl->pMouseEventHandler = nullptr;
        }
#endif
        impl->titleMouseReleaseEvent();
    }

#ifdef Q_OS_MACOS
    bool CFloatingPanel::event(QEvent* e)
    {
        switch (impl->DraggingState)
        {
        case Drag_Inactive:
            {
                // Normally we would check here, if the left mouse button is pressed.
                // But from QT version 5.12.2 on the mouse events from
                // QEvent::NonClientAreaMouseButtonPress return the wrong mouse button
                // The event always returns Qt::RightButton even if the left button
                // is sigClicked.
                // It is really great to work around the whole NonClientMouseArea
                // bugs
#if (QT_VERSION >= QT_VERSION_CHECK(5, 12, 2))
                if (e->type() == QEvent::NonClientAreaMouseButtonPress /*&& QGuiApplication::mouseButtons().testFlag(Qt::LeftButton)*/)
#else
                if (e->type() == QEvent::NonClientAreaMouseButtonPress && QGuiApplication::mouseButtons().testFlag(Qt::LeftButton))
#endif
                {
                    TK_PRINT("pFloatingWidget::event Event::NonClientAreaMouseButtonPress" << e->type());
                    impl->m_ptDragStart = pos();
                    impl->setState(Drag_MousePressed);
                }
            }
            break;

        case Drag_MousePressed:
            switch (e->type())
            {
            case QEvent::NonClientAreaMouseButtonDblClick:
                TK_PRINT("pFloatingWidget::event QEvent::NonClientAreaMouseButtonDblClick");
                impl->setState(Drag_Inactive);
                break;

            case QEvent::Resize:
                // If the first event after the mouse press is a resize event, then
                // the user resizes the window instead of dragging it around.
                // But there is one exception. If the window is maximized,
                // then dragging the window via title bar will cause the widget to
                // leave the maximized state. This in turn will trigger a resize event.
                // To know, if the resize event was triggered by user via moving a
                // corner of the window frame or if it was caused by a windows state
                // change, we check, if we are not in maximized state.
                if (!isMaximized())
                {
                    impl->setState(Drag_Inactive);
                }
                break;

            default:
                break;
            }
            break;

        case Drag_WidgetDragging:
            if (e->type() == QEvent::NonClientAreaMouseButtonRelease)
            {
                TK_PRINT("pFloatingWidget::event QEvent::NonClientAreaMouseButtonRelease");
                impl->titleMouseReleaseEvent();
            }
            break;

        default:
            break;
        }

#if (ADS_DEBUG_LEVEL > 0)
        qDebug() << QTime::currentTime() << "CFloatingPanel::event " << e->type();
#endif
        return QWidget::event(e);
    }

    void CFloatingPanel::moveEvent(QMoveEvent* e)
    {
        QWidget::moveEvent(e);
        switch (impl->DraggingState)
        {
        case Drag_MousePressed:
            impl->setState(Drag_WidgetDragging);
            impl->updateDropOverlays(QCursor::pos());
            break;

        case Drag_WidgetDragging:
            impl->updateDropOverlays(QCursor::pos());
            // In OSX when hiding the pDockAreaOverlay the application would set
            // the main window as the active window for some reason. This fixes
            // that by resetting the active window to the floating widget after
            // updating the overlays.
            activateWindow();
            break;
        default:
            break;
        }
    }
#endif


#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
    void CFloatingPanel::slotMaximizeRequest()
    {
        if (windowState() == Qt::WindowMaximized)
        {
            slotShowNormal();
        }
        else
        {
            showMaximized();
        }
    }

    void CFloatingPanel::slotShowNormal(bool bFixGeometry)
    {
        if (windowState() == Qt::WindowMaximized)
        {
            QRect oldNormal = normalGeometry();
            Super::slotShowNormal();
            if (bFixGeometry)
            {
                setGeometry(oldNormal);
            }
        }
        if (impl->m_pTitleBar)
        {
            impl->m_pTitleBar->setMaximizedIcon(false);
        }
    }

    void CFloatingPanel::showMaximized()
    {
        Super::showMaximized();
        if (impl->m_pTitleBar)
        {
            impl->m_pTitleBar->setMaximizedIcon(true);
        }
    }

    bool CFloatingPanel::isMaximized() const
    {
        return windowState() == Qt::WindowMaximized;
    }

    void CFloatingPanel::show()
    {
        // Prevent this window from showing in the taskbar and pager (alt+tab)
        xcb_add_prop(true, winId(), "_NET_WM_STATE", "_NET_WM_STATE_SKIP_TASKBAR");
        xcb_add_prop(true, winId(), "_NET_WM_STATE", "_NET_WM_STATE_SKIP_PAGER");
        Super::show();
    }

    void CFloatingPanel::resizeEvent(QResizeEvent* e)
    {
        impl->m_bResizing = true;
        Super::resizeEvent(e);
    }

    void CFloatingPanel::moveEvent(QMoveEvent* event)
    {
        Super::moveEvent(event);
        if (!impl->m_bResizing && event->spontaneous() && impl->m_bMousePressed)
        {
            impl->setState(Drag_WidgetDragging);
            impl->updateDropOverlays(QCursor::pos());
        }
        impl->m_bResizing = false;
    }

    bool CFloatingPanel::event(QEvent* e)
    {
        bool result = Super::event(e);
        switch (e->type())
        {
        case QEvent::WindowActivate:
            impl->m_bMousePressed = false;
            break;
        case QEvent::WindowDeactivate:
            impl->m_bMousePressed = true;
            break;
        default:
            break;
        }
        return result;
    }

    bool CFloatingPanel::hasNativeTitleBar()
    {
        return impl->m_pTitleBar == nullptr;
    }
#endif
} // namespace tkb
// EOF CFloatingPanel.cpp
