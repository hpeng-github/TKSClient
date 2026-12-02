#include "CDockDef.h"
#include "CDockSplitter.h"

namespace tkb
{
    const r_int32 FloatingWidgetDragStartEvent = QEvent::registerEventType();
    const r_int32 DockedWidgetDragStartEvent = QEvent::registerEventType();
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
    static QString _window_manager;
    static QHash<QString, xcb_atom_t> _xcb_atom_cache;


    //============================================================================
    bool is_platform_x11()
    {
        return QGuiApplication::platformName() == QLatin1String("xcb");
    }


    //============================================================================
    xcb_connection_t* x11_connection()
    {
        if (!qApp)
            return nullptr;
        QPlatformNativeInterface* native = qApp->platformNativeInterface();
        if (!native)
            return nullptr;

        void* connection = native->nativeResourceForIntegration(QByteArray("connection"));
        return reinterpret_cast<xcb_connection_t*>(connection);
    }


    //============================================================================
    xcb_atom_t xcb_get_atom(const char* name)
    {
        if (!is_platform_x11())
        {
            return XCB_ATOM_NONE;
        }
        QString key = QString(name);
        if (_xcb_atom_cache.contains(key))
        {
            return _xcb_atom_cache[key];
        }
        xcb_connection_t* connection = x11_connection();
        xcb_intern_atom_cookie_t request = xcb_intern_atom(connection, 1, strlen(name), name);
        xcb_intern_atom_reply_t* reply = xcb_intern_atom_reply(connection, request, nullptr);
        if (!reply)
        {
            return XCB_ATOM_NONE;
        }
        xcb_atom_t atom = reply->atom;
        if (atom == XCB_ATOM_NONE)
        {
            ADS_PRINT("Unknown Atom response from XServer: " << name);
        }
        else
        {
            _xcb_atom_cache.insert(key, atom);
        }
        free(reply);
        return atom;
    }


    //============================================================================
    void xcb_update_prop(bool set, WId window, const char* type, const char* prop, const char* prop2)
    {
        xcb_connection_t* connection = x11_connection();
        xcb_atom_t type_atom = xcb_get_atom(type);
        xcb_atom_t prop_atom = xcb_get_atom(prop);
        xcb_client_message_event_t event;
        event.response_type = XCB_CLIENT_MESSAGE;
        event.format = 32;
        event.sequence = 0;
        event.window = window;
        event.type = type_atom;
        event.data.data32[0] = set ? 1 : 0;
        event.data.data32[1] = prop_atom;
        event.data.data32[2] = prop2 ? xcb_get_atom(prop2) : 0;
        event.data.data32[3] = 0;
        event.data.data32[4] = 0;

        xcb_send_event(connection, 0, window,
            XCB_EVENT_MASK_STRUCTURE_NOTIFY | XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_PROPERTY_CHANGE,
            (const char*)&event);
        xcb_flush(connection);
    }


    //============================================================================
    xcb_get_property_reply_t* _xcb_get_props(WId window, const char* type, r_uint32 atom_type)
    {
        if (!is_platform_x11())
        {
            return nullptr;
        }
        xcb_connection_t* connection = x11_connection();
        xcb_atom_t type_atom = xcb_get_atom(type);
        if (type_atom == XCB_ATOM_NONE)
        {
            return nullptr;
        }
        xcb_get_property_cookie_t request = xcb_get_property_unchecked(connection, 0, window, type_atom, atom_type, 0, 1024);
        xcb_get_property_reply_t* reply = xcb_get_property_reply(connection, request, nullptr);
        if (reply && reply->type != atom_type)
        {
            ADS_PRINT("ATOM TYPE MISMATCH (" << type << "). Expected: " << atom_type << "  but got " << reply->type);
            free(reply);
            return nullptr;
        }
        return reply;
    }


    //============================================================================
    template <typename T>
    void xcb_get_prop_list(WId window, const char* type, QVector<T>& ret, r_uint32 atom_type)
    {
        xcb_get_property_reply_t* reply = _xcb_get_props(window, type, atom_type);
        if (reply && reply->format == 32 && reply->type == atom_type && reply->value_len > 0)
        {
            const xcb_atom_t* data = static_cast<const T*>(xcb_get_property_value(reply));
            ret.resize(reply->value_len);
            memcpy((void*)&ret.first(), (void*)data, reply->value_len * sizeof(T));
        }
        free(reply);
    }


    //============================================================================
    QString xcb_get_prop_string(WId window, const char* type)
    {
        QString ret;
        // try utf8 first
        xcb_atom_t utf_atom = xcb_get_atom("UTF8_STRING");
        if (utf_atom != XCB_ATOM_NONE)
        {
            xcb_get_property_reply_t* reply = _xcb_get_props(window, type, utf_atom);
            if (reply && reply->format == 8 && reply->type == utf_atom)
            {
                const char* value = reinterpret_cast<const char*>(xcb_get_property_value(reply));
                ret = QString::fromUtf8(value, xcb_get_property_value_length(reply));
                free(reply);
                return ret;
            }
            free(reply);
        }
        // Fall back to XCB_ATOM_STRING
        xcb_get_property_reply_t* reply = _xcb_get_props(window, type, XCB_ATOM_STRING);
        if (reply && reply->format == 8 && reply->type == XCB_ATOM_STRING)
        {
            const char* value = reinterpret_cast<const char*>(xcb_get_property_value(reply));
            ret = QString::fromLatin1(value, xcb_get_property_value_length(reply));
        }
        free(reply);
        return ret;
    }


    //============================================================================
    bool xcb_dump_props(WId window, const char* type)
    {
        QVector<xcb_atom_t> atoms;
        xcb_get_prop_list(window, type, atoms, XCB_ATOM_ATOM);
        qDebug() << "\n\n!!!" << type << "  -  " << atoms.length();
        xcb_connection_t* connection = x11_connection();
        for (xcb_atom_t atom : atoms)
        {
            xcb_get_atom_name_cookie_t foo = xcb_get_atom_name(connection, atom);
            xcb_get_atom_name_reply_t* bar = xcb_get_atom_name_reply(connection, foo, nullptr);
            qDebug() << "\t" << xcb_get_atom_name_name(bar);
            free(bar);
        }
        return true;
    }


    //============================================================================
    void xcb_add_prop(bool state, WId window, const char* type, const char* prop)
    {
        if (!is_platform_x11())
        {
            return;
        }
        xcb_atom_t prop_atom = xcb_get_atom(prop);
        xcb_atom_t type_atom = xcb_get_atom(type);
        if (prop_atom == XCB_ATOM_NONE || type_atom == XCB_ATOM_NONE)
        {
            return;
        }
        QVector<xcb_atom_t> atoms;
        xcb_get_prop_list(window, type, atoms, XCB_ATOM_ATOM);
        r_int32 index = atoms.indexOf(prop_atom);
        if (state && index == -1)
        {
            atoms.push_back(prop_atom);
        }
        else if (!state && index >= 0)
        {
            atoms.remove(index);
        }
        xcb_connection_t* connection = x11_connection();
        xcb_change_property(connection, XCB_PROP_MODE_REPLACE, window, type_atom, XCB_ATOM_ATOM, 32, atoms.count(), atoms.constData());
        xcb_flush(connection);
    }


    //============================================================================
    QString detectWindowManagerX11()
    {
        // Tries to detect the windowmanager via X11.
        // See: https://specifications.freedesktop.org/wm-spec/1.3/ar01s03.html#idm46018259946000
        if (!is_platform_x11())
        {
            return "UNKNOWN";
        }
        xcb_connection_t* connection = x11_connection();
        xcb_screen_t* first_screen = xcb_setup_roots_iterator(xcb_get_setup(connection)).data;
        if (!first_screen)
        {
            ADS_PRINT("No screen found via XCB.");
            return "UNKNOWN";
        }
        // Get supporting window ()
        xcb_window_t root = first_screen->root;
        xcb_window_t support_win = 0;
        QVector<xcb_window_t> sup_windows;
        xcb_get_prop_list(root, "_NET_SUPPORTING_WM_CHECK", sup_windows, XCB_ATOM_WINDOW);
        if (sup_windows.length() == 0)
        {
            // This doesn't seem to be in use anymore, but wmctrl does the same so lets play safe.
            // Both XCB_ATOM_CARDINAL and XCB_ATOM_WINDOW break down to a r_uint32, so reusing sup_windows should be fine.
            xcb_get_prop_list(root, "_WIN_SUPPORTING_WM_CHECK", sup_windows, XCB_ATOM_CARDINAL);
        }
        if (sup_windows.length() == 0)
        {
            ADS_PRINT("Failed to get the supporting window on non EWMH comform WM.");
            return "UNKNOWN";
        }
        support_win = sup_windows[0];
        QString ret = xcb_get_prop_string(support_win, "_NET_WM_NAME");
        if (ret.length() == 0)
        {
            ADS_PRINT("Empty WM name occurred.");
            return "UNKNOWN";
        }
        return ret;
    }

    //============================================================================
    QString windowManager()
    {
        if (_window_manager.length() == 0)
        {
            _window_manager = detectWindowManagerX11();
        }
        return _window_manager;
    }
#endif

    void repolishStyle(QWidget* pWidget, ERepolishChildOptions eOption)
    {
        if (!pWidget)
        {
            return;
        }
        pWidget->style()->unpolish(pWidget);
        pWidget->style()->polish(pWidget);

        if (Repolish_Ignore == eOption)
        {
            return;
        }

        QList<QWidget*> childrens = pWidget->findChildren<QWidget*>(QString(),
            (Repolish_Direct == eOption) ? Qt::FindDirectChildrenOnly : Qt::FindChildrenRecursively);

        for (QWidget* pChild : childrens)
        {
            pChild->style()->unpolish(pChild);
            pChild->style()->polish(pChild);
        }
    }

    CDockInsertParam dockAreaInsertParameters(EDockAreaState area)
    {
        switch (area)
        {
        case Area_Top: return CDockInsertParam(Qt::Vertical, false);
        case Area_Right: return CDockInsertParam(Qt::Horizontal, true);
        case Area_Center:
        case Area_Bottom: return CDockInsertParam(Qt::Vertical, true);
        case Area_Left: return CDockInsertParam(Qt::Horizontal, false);
        default: CDockInsertParam(Qt::Vertical, false);
        } 

        return CDockInsertParam(Qt::Vertical, false);
    }

    bool isSideBarArea(EDockAreaState area)
    {
        return toSideBarLocation(area) != SB_None;
    }

    bool isHorizontalSideBarLocation(ESideBarLocation location)
    {
        switch (location)
        {
        case SB_Top:
        case SB_Bottom: return true;
        case SB_Left:
        case SB_Right: return false;
        default:
            return false;
        }

        return false;
    }

    QRect globalGeometry(QWidget* pWidget)
    {
        QRect rt = pWidget->geometry();
        rt.moveTopLeft(pWidget->mapToGlobal(QPoint(0, 0)));
        return rt;
    }

    QPixmap createTransparentPixmap(const QPixmap& source, qreal opacity)
    {
        QPixmap transparentPixmap(source.size());
        transparentPixmap.fill(Qt::transparent);
        QPainter p(&transparentPixmap);
        p.setOpacity(opacity);
        p.drawPixmap(0, 0, source);
        return transparentPixmap;
    }

    ESideBarLocation toSideBarLocation(EDockAreaState eArea)
    {
        switch (eArea)
        {
        case Area_LeftAuto: return SB_Left;
        case Area_RightAuto: return SB_Right;
        case Area_TopAuto: return SB_Top;
        case Area_BottomAuto: return SB_Bottom;
        default:
            return SB_None;
        }

        return SB_None;
    }

    void setButtonIcon(QAbstractButton* button, QStyle::StandardPixmap standarPixmap, ETitleBarIcon eCustomIconID)
    {
        // First we try to use custom icons if available
        QIcon Icon; /*= CDockConfig::iconProvider().customIcon(eCustomIconID);
        if (!Icon.isNull())
        {
            button->setIcon(Icon);
            return;
        }*/

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        button->setIcon(button->style()->standardIcon(standarPixmap));
#else
        // The standard icons does not look good on high DPI screens so we create
        // our own "standard" icon here.
        QPixmap normalPixmap = button->style()->standardPixmap(standarPixmap, 0, button);
        Icon.addPixmap(createTransparentPixmap(normalPixmap, 0.25), QIcon::Disabled);
        Icon.addPixmap(normalPixmap, QIcon::Normal);
        button->setIcon(Icon);
#endif
    }

    void hideEmptyParentSplitters(CDockSplitter* pSplitter)
    {
        while (pSplitter && pSplitter->isVisible())
        {
            if (!pSplitter->hasVisibleContent())
            {
                pSplitter->hide();
            }
            pSplitter = findParent<CDockSplitter*>(pSplitter);
        }
    }

    void replaceSplitterWidget(QSplitter* pSplitter, QWidget* pFrom, QWidget* pTo)
    {
        r_int32 nIndex = pSplitter->indexOf(pFrom);
        pFrom->setParent(nullptr);
        pSplitter->insertWidget(nIndex, pTo);
    }

}