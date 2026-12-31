#include "CComboBox.h"
#include "CScrollBar.h"
#include <UiResource/CThemeManager.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <QtAwesome/QtAwesome.h>
#include <QtCore/QStandardPaths>
#include <QtGui/QPixmap>
#include <QtWidgets/qlistview.h>
#include <QtWidgets/qlineedit.h>

namespace tkb
{
    /************************************************************************/
    /* class CComboBox                                                      */
    /************************************************************************/
    CComboBox::CComboBox(r_int32 nID, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QComboBox>(parent)
        , c_nID(nID)
        , m_fontKey(EThemeFont::FNT_Normal)
        , m_callback(IndexChangeCallback())
        , m_pListView(nullptr)
        , m_bDeliverFocusOut(true)
        , m_bEnableDeFocusOutWhenPop(true)
        , m_bPopupUpward(false)
    {
        m_pListView = new QListView();
        m_pListView->setResizeMode(QListView::Adjust);
        m_pListView->setVerticalScrollBar(new CScrollBar(Qt::Vertical, Qt::Vertical, this));
        m_pListView->setHorizontalScrollBar(new CScrollBar(Qt::Horizontal, Qt::Horizontal, this));
        setView(m_pListView);

        resetStyleSheet();

        connect(this, SIGNAL(activated(int)), SLOT(slotItemActivated(int)));
        connect(this, SIGNAL(textActivated(const QString&)), SLOT(slotItemActivated(const QString&)));
        connect(this, SIGNAL(editTextChanged(const QString&)), SLOT(slotEditTextChanged(const QString&)));
        connect(this, SIGNAL(currentTextChanged(const QString&)), this, SLOT(slotCurrentTextChanged(const QString&)));
        connect(this, SIGNAL(currentIndexChanged(int)), SLOT(slotIndexChanged(int)));
        connect(this, SIGNAL(currentTextChanged(const QString&)), SLOT(slotIndexChanged(const QString&)));
    }

    CComboBox::~CComboBox()
    {

    }

    void CComboBox::hidePopup()
    {
        QComboBox::hidePopup();

        if (!m_bEnableDeFocusOutWhenPop)
        {
            m_bDeliverFocusOut = true;
        }
        // deliverEvent(XP::EVT_COMBO_BOX_HIDE_POP, c_nID);
    }

    void CComboBox::showPopup()
    {
        QComboBox::showPopup();

        if (m_bPopupUpward)
        {
            // 将弹出视图移动到 combo box 上方
            QWidget* pPopup = m_pListView ? m_pListView->window() : nullptr;
            if (!pPopup) pPopup = this->window();
            if (pPopup)
            {
                QPoint pt = mapToGlobal(QPoint(0, 0));
                r_int32 nPopupH = pPopup->height();
                pPopup->move(pt.x(), pt.y() - nPopupH);
            }
        }

        if (!m_bEnableDeFocusOutWhenPop)
        {
            m_bDeliverFocusOut = false;
        }
    }

    void CComboBox::setEditable(bool bEditable)
    {
        QComboBox::setEditable(bEditable);

        if (bEditable)
        {
            connect(lineEdit(), SIGNAL(returnPressed()), this, SLOT(slotReturnPressed()));
        }
        else
        {
            disconnect(this, SLOT(slotReturnPressed()));
        }
    }

    void CComboBox::setFontKey(EThemeFont eThemeFont)
    {
        if (eThemeFont != m_fontKey)
        {
            m_fontKey = eThemeFont;
            resetStyleSheet();
        }
    }

    void CComboBox::removeView()
    {
        tku::safeDeletePtr(m_pListView);
    }

    void CComboBox::setViewWidth(r_int32 nWidth)
    {
        if (nullptr != m_pListView)
        {
            m_pListView->setFixedWidth(nWidth);
        }
    }

    void CComboBox::adjustViewWidthToContents()
    {
        if (nullptr != m_pListView)
        {
            r_int32 nWidth = 0;
            QFontMetrics fm = QFontMetrics(m_pListView->font());
            for (r_int32 nIndex = 0; nIndex < count(); ++nIndex)
            {
                nWidth = max(nWidth, fm.horizontalAdvance(itemText(nIndex)));
            }
            m_pListView->setFixedWidth(nWidth != 0 ? max(width(), nWidth + 20) : width());
        }
    }

    void CComboBox::setEnableDeFocusOutWhenPop(bool bEnable)
    {
        m_bEnableDeFocusOutWhenPop = bEnable;
    }

    void CComboBox::setPopupUpward(bool bUpward)
    {
        m_bPopupUpward = bUpward;
    }

    void CComboBox::setIndexChangeCallbackFunc(const IndexChangeCallback& cb)
    {
        m_callback = cb;
    }

    void CComboBox::slotReturnPressed()
    {
        // deliverEvent(XP::EVT_COMBO_BOX_EDIT_RETURN_PRESSED, c_nID, 0, lineEdit()->text(), this);
    }

    void CComboBox::slotIndexChanged(int nIndex)
    {
        QVariant var = itemData(nIndex);
        // deliverEvent(XP::EVT_COMBO_BOX_CHANGE_INDEX, c_nID, nIndex, QString::number(m_nParam), &var);
    }

    void CComboBox::slotIndexChanged(const QString& qsText)
    {
        // deliverEvent(XP::EVT_COMBO_BOX_CHANGE_TEXT, c_nID, m_nParam, qsText);
    }

    void CComboBox::slotItemActivated(int nIndex)
    {
        QVariant var = itemData(nIndex);
        // deliverEvent(XP::EVT_COMBO_BOX_ACTIVATE_INDEX, c_nID, nIndex, QString::number(m_nParam), &var);
        if (!m_callback.empty())
        {
            m_callback(nIndex, itemText(nIndex));
        }
    }

    void CComboBox::slotItemActivated(const QString& qsText)
    {
        //deliverEvent(XP::EVT_COMBO_BOX_ACTIVATE_TEXT, c_nID, m_nParam, qsText);

        emit commitData(this);
    }

    void CComboBox::slotEditTextChanged(const QString& qsText)
    {
        // deliverEvent(XP::EVT_COMBO_BOX_EDIT_TEXT_CHANGED, c_nID, m_nParam, qsText);
    }

    void CComboBox::slotCurrentTextChanged(const QString& qsText)
    {
        // deliverEvent(XP::EVT_COMBO_BOX_CURRENT_TEXT_CHANGED, c_nID, m_nParam, qsText);
    }

    void CComboBox::focusOutEvent(QFocusEvent* e)
    {
        QComboBox::focusOutEvent(e);

        if (m_bDeliverFocusOut)
        {
            // deliverEvent(XP::EVT_COMBO_BOX_FOCUS_OUT, c_nID, currentIndex(), currentText());
        }
    }

    void CComboBox::scaleChanged()
    {
        resetStyleSheet();
        adjustViewWidthToContents();
    }

    void CComboBox::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        resetStyleSheet();
    }

    void CComboBox::resetStyleSheet()
    {
        // 用 QtAwesome 渲染 caret-down 箭头到临时文件
        static QString s_arrowPath;
        QColor arrowColor = TK_CLR(CLR_TXT_Normal);
        QVariantMap opts;
        opts["color"] = arrowColor;
        QIcon icon = CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_chevron_down, opts);
        QPixmap px = icon.pixmap(QSize(14, 14));
        bool bHasArrow = !px.isNull();
        if (bHasArrow)
        {
            if (s_arrowPath.isEmpty())
                s_arrowPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/tks_combo_arrow.png";
            px.save(s_arrowPath, "PNG");
        }

        QString arrowCss;
        if (bHasArrow)
        {
            arrowCss = QString("image: url(%1); width: 11px; height: 11px;").arg(s_arrowPath);
        }
        else
        {
            arrowCss = QString(
                "border-left: 4px solid transparent;"
                "border-right: 4px solid transparent;"
                "border-top: 5px solid %1;"
                "width: 0; height: 0;").arg(arrowColor.name());
        }

        QString qs = QString(
            "QComboBox {"
            "  background: %1;"
            "  border: 1px solid %2;"
            "  border-radius: 6px;"
            "  padding: 4px 12px 4px 14px;"
            "  color: %3;"
            "}"
            "QComboBox:hover { border-color: %4; }"
            "QComboBox::drop-down {"
            "  border: none;"
            "  width: 22px;"
            "}"
            "QComboBox::down-arrow { %5 }"
            "QComboBox QAbstractItemView {"
            "  background: %1;"
            "  border: 1px solid %2;"
            "  border-radius: 6px;"
            "  padding: 6px;"
            "  outline: none;"
            "  selection-background-color: %6;"
            "  selection-color: %3;"
            "}"
        ).arg(TK_CLR(CLR_BasicBase).name(),
              TK_CLR(CLR_BasicBorder).name(),
              TK_CLR(CLR_TXT_Normal).name(),
              TK_CLR(CLR_TXT_HoverNormal).name(),
              arrowCss,
              TK_CLR(CLR_Nav_Selected).name());
        setStyleSheet(qs);
    }

}