#include "CLineEdit.h"
#include <utils_ui/commonFunc.h>
#include <utils_ui/keyboardFunc.h>
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CLineEdit                                                      */
    /************************************************************************/
    CLineEdit::CLineEdit(r_int32 nID, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QLineEdit>(parent)
        , c_nID(nID)
        , m_eValueType(QVariant::String)
        , m_rtTipShow(QRect(-1, -1, 0, 0))
        , m_bShowTip(true)
        , m_bAutoSelectALL(true)
        , m_bFirstMousePress(true)
        , m_bShowInvalidateTip(false)
        , m_bShowLabelBackground(true)
        , m_bClearFocusWhenEnterPressed(false)
        , m_pIcon(nullptr)
        , m_labelBackColor(EThemeColor::CLR_TXT_Normal)
        , m_hintTextColor(EThemeColor::CLR_TXT_Normal)
        , m_hintTextFont(EThemeFont::FNT_Normal)
        , m_labelTextColor(EThemeColor::CLR_TXT_Normal)
        , m_labelTextFont(EThemeFont::FNT_Normal)
        , m_textFont(EThemeFont::FNT_Normal)
    {

    }

    CLineEdit::CLineEdit(r_int32 nID, const char* const szImage, r_int32 nSrcImageX1, r_int32 nSrcImageX2, r_int32 nSrcImageY1, r_int32 nSrcImageY2, QWidget* parent /*= nullptr */)
        : CEventWidgetT<QLineEdit>(parent)
        , c_nID(nID)
        , m_eValueType(QVariant::String)
        , m_rtTipShow(QRect(-1, -1, 0, 0))
        , m_bShowTip(true)
        , m_bAutoSelectALL(true)
        , m_bFirstMousePress(true)
        , m_bShowInvalidateTip(false)
        , m_bShowLabelBackground(true)
        , m_bClearFocusWhenEnterPressed(false)
        , m_pIcon(nullptr)
        , m_labelBackColor(EThemeColor::CLR_TXT_Normal)
        , m_hintTextColor(EThemeColor::CLR_TXT_Normal)
        , m_hintTextFont(EThemeFont::FNT_Normal)
        , m_labelTextColor(EThemeColor::CLR_TXT_Normal)
        , m_labelTextFont(EThemeFont::FNT_Normal)
        , m_textFont(EThemeFont::FNT_Normal)
    {
        setFrame(false);
        installEventFilter(this);

        connect(this, SIGNAL(editingFinished()), SLOT(slotEditingFinished()));
        connect(this, SIGNAL(returnPressed()), this, SLOT(slotReturnPressed()));
        connect(this, SIGNAL(textEdited(const QString&)), SLOT(slotTextEdited(const QString&)));
        connect(this, SIGNAL(textChanged(const QString&)), SLOT(slotTextChanged(const QString&)));
    }

    CLineEdit::~CLineEdit()
    {

    }

    r_int32 CLineEdit::toInt() const
    {
        QString qsText = text();
        return qsText.toInt();
    }

    double CLineEdit::toDouble() const
    {
        QString qsText = text();
        return qsText.toDouble();
    }

    r_int64 CLineEdit::toLongLong() const
    {
        QString qsText = text();
        return qsText.toLongLong();
    }

    QString CLineEdit::toString() const
    {
        QString qsText = text();
        return qsText;
    }

    void CLineEdit::setInt(r_int32 nValue)
    {
        m_eValueType = QVariant::Int;
        const QValidator* pValidator = dynamic_cast<const QValidator*>(validator());
        QString qs = tku::isInvalidValue<r_int32>(nValue) ? "" : QString::number(nValue);
        if (nullptr != pValidator)
        {
            r_int32 pos = -1;
            if (pValidator->validate(qs, pos) != QValidator::Acceptable)
            {
                pValidator->fixup(qs);
            }
        }
        if (text() != qs)
        {
            setTextRs(qs);
        }
    }

    void CLineEdit::setDouble(double dValue)
    {
        m_eValueType = QVariant::Double;
        const QDoubleValidator* pValidator = dynamic_cast<const QDoubleValidator*>(validator());
        QString qsValue = "";
        if (nullptr != pValidator)
        {
            r_int32 pos = -1;
            qsValue = tkb::formatDouble(dValue, static_cast<tku::EFormatFlag>(m_nNumberFormat | tkb::precisionToFlag(pValidator ? pValidator->decimals() : 2)));
            if (pValidator->validate(qsValue, pos) != QValidator::Acceptable)
            {
                pValidator->fixup(qsValue);
            }
        }

        if (text() != qsValue)
        {
            setTextRs(qsValue);
        }
    }

    void CLineEdit::setLongLong(r_int64 llValue)
    {
        m_eValueType = QVariant::LongLong;
        const QDoubleValidator* pValidator = dynamic_cast<const QDoubleValidator*>(validator());
        QString qsValue = "";
        if (nullptr != pValidator)
        {
            r_int32 pos = -1;
            qsValue = tkb::formatLonglong(llValue, m_nNumberFormat);
            if (pValidator->validate(qsValue, pos) != QValidator::Acceptable)
            {
                pValidator->fixup(qsValue);
            }
        }

        if (text() != qsValue)
        {
            setTextRs(qsValue);
        }
    }

    void CLineEdit::setString(const QString& qsText)
    {
        m_eValueType = QVariant::String;
        if (text() != qsText)
        {
            setTextRs(qsText);
        }
    }

    void CLineEdit::setValueType(QVariant::Type eType)
    {
        m_eValueType = eType;
    }

    QVariant::Type CLineEdit::getValueType() const
    {
        return m_eValueType;
    }

    void CLineEdit::setTextRs(const QString& qsText)
    {
        r_int32 nStart = selectionStart();
        r_int32 nLen = selectedText().size();
        setText(qsText);
        if (nStart >= 0 && nStart < nLen)
        {
            r_int32 nTextLen = qsText.length();
            setSelection(nStart, qMax(nLen, nTextLen));
        }
    }

    void CLineEdit::setColorKey(EThemeColor eThemeColor)
    {
        QPalette pl = palette();
        pl.setColor(QPalette::Text, TK_CLR(eThemeColor));
        setPalette(pl);
    }

    void CLineEdit::setTextFontKey(EThemeFont eThemeFont)
    {
        m_textFont = eThemeFont;
    }

    void CLineEdit::setEmptyHintText(const QString& qsText)
    {
        m_qsEmptyHintText = qsText;
        update();
    }

    void CLineEdit::setEmptyHintColor(EThemeColor eThemeColor)
    {
        m_hintTextColor = eThemeColor;
        update();
    }

    void CLineEdit::setEmptyHintFont(EThemeFont eThemeFont)
    {
        m_hintTextFont = eThemeFont;
        update();
    }

    void CLineEdit::setAutoSelectAll(bool bSelectAll)
    {
        m_bAutoSelectALL = bSelectAll;
    }

    void CLineEdit::setShowInvalidHint(bool bHint)
    {
        m_bShowInvalidateTip = bHint;

        /*if (m_bShowInvalidateTip)
        {
            const QIntValidator* pIntValidator = dynamic_cast<const QIntValidator*>(validator());
            if (nullptr != pIntValidator)
            {
                connect(pIntValidator, SIGNAL(sigInvalidate(r_int32, r_int32)), this, SLOT(slotIntInvalidate(r_int32, r_int32)));
                connect(pIntValidator, SIGNAL(sigInvalidMinStep(r_int32)), this, SLOT(slotIntInvalidMinStep(r_int32)));
            }

            const CDoubleValidator* pDoubleValidator = dynamic_cast<const CDoubleValidator*>(validator());
            if (nullptr != pDoubleValidator)
            {
                connect(pDoubleValidator, SIGNAL(sigInvalidate(double, double)), this, SLOT(slotDoubleInvalidate(double, double)));
                connect(pDoubleValidator, SIGNAL(sigInvalidMinStep(double)), this, SLOT(slotDoubleInvalidMinStep(double)));
            }

            const CLongLongValidator* pLongLongValidator = dynamic_cast<const CLongLongValidator*>(validator());
            if (nullptr != pLongLongValidator)
            {
                connect(pLongLongValidator, SIGNAL(sigInvalidate(r_int64, r_int64)), this, SLOT(slotLongLongInvalidate(r_int64, r_int64)));
                connect(pLongLongValidator, SIGNAL(sigInvalidMinStep(r_int64)), this, SLOT(slotLongLongInvalidMinStep(r_int64)));
            }
        }
        else
        {
            const CIntValidator* pIntValidator = dynamic_cast<const CIntValidator*>(validator());
            if (nullptr != pIntValidator)
            {
                disconnect(pIntValidator, SIGNAL(sigInvalidate(r_int32, r_int32)), this, SLOT(slotIntInvalidate(r_int32, r_int32)));
                disconnect(pIntValidator, SIGNAL(sigInvalidMinStep(r_int32)), this, SLOT(slotIntInvalidMinStep(r_int32)));
            }

            const CDoubleValidator* pDoubleValidator = dynamic_cast<const CDoubleValidator*>(validator());
            if (nullptr != pDoubleValidator)
            {
                disconnect(pDoubleValidator, SIGNAL(sigInvalidate(double, double)), this, SLOT(slotDoubleInvalidate(double, double)));
                disconnect(pDoubleValidator, SIGNAL(sigInvalidMinStep(double)), this, SLOT(slotDoubleInvalidMinStep(double)));
            }

            const CLongLongValidator* pLongLongValidator = dynamic_cast<const CLongLongValidator*>(validator());
            if (nullptr != pLongLongValidator)
            {
                disconnect(pLongLongValidator, SIGNAL(sigInvalidate(r_int64, r_int64)), this, SLOT(slotLongLongInvalidate(r_int64, r_int64)));
                disconnect(pLongLongValidator, SIGNAL(sigInvalidMinStep(r_int64)), this, SLOT(slotLongLongInvalidMinStep(r_int64)));
            }
        }*/
    }

    tku::EFormatFlag CLineEdit::numberFlag() const
    {
        return m_nNumberFormat;
    }

    void CLineEdit::setNumberFormatFlag(tku::EFormatFlag eFlag)
    {
        m_nNumberFormat = eFlag;
    }

    QString CLineEdit::getNumberFlagText(const QString& qsText) const
    {
        if (m_nNumberFormat != tku::FNF_SEGMENTED_THREE && m_nNumberFormat != tku::FNF_SEGMENTED_FOUR)        {
            return qsText;
        }

        // 调整字符串
        QString qsTargetText;
        r_int32 nLenth = qsText.length();
        r_int32 nSubIndex = qsText.indexOf(".");
        QString qsLeftText = qsText;
        QString qsDecimal = "";
        if (nSubIndex != -1)
        {
            qsDecimal = qsText.right(qsText.length() - nSubIndex);
            qsLeftText = qsText.left(nSubIndex);
        }

        r_int32 nStart = 0;
        r_int32 nLeftLength = qsLeftText.length();
        r_int32 nDela = m_nNumberFormat & tku::FNF_SEGMENTED_THREE ? 3 : (m_nNumberFormat & tku::FNF_SEGMENTED_FOUR) ? 4 : 1;
        r_int32 nIdx = nLeftLength % nDela;
        QStringList strList;
        if (nIdx != 0)
        {
            strList.push_back(qsText.mid(0, nIdx));
            nStart += nIdx;
        }

        while (nStart < nLeftLength)
        {
            strList.push_back(qsText.mid(nStart, nDela));
            nStart += nDela;
        }
        if (m_nNumberFormat & tku::FNF_SEGMENTED_COMMA)
        {
            qsTargetText = strList.join(",");
        }
        else if (m_nNumberFormat & tku::FNF_SEGMENTED_SPACE)
        {
            qsTargetText = strList.join(" ");
        }

        if (!qsDecimal.isEmpty())
        {
            qsTargetText = qsTargetText + qsDecimal;
        }
        return qsTargetText;
    }

    QString CLineEdit::getOriginalText() const
    {
        QString qsText = text();
        qsText.replace(",", "");
        qsText.replace(" ", "");
        return qsText;
    }

    QRect CLineEdit::getTipShowRect() const
    {
        return m_rtTipShow;
    }

    void CLineEdit::setShowTip(bool showTipFlag)
    {
        m_bShowTip = showTipFlag;
    }

    void CLineEdit::setClearFocusWhenEnterPressed(bool bClear)
    {
        m_bClearFocusWhenEnterPressed = bClear;
    }

    void CLineEdit::slotTimeout()
    {
        
    }

    void CLineEdit::slotReturnPressed()
    {
        // deliverEvent(EVT_LINEEDIT_EDITING_RETURN_PRESSED, c_nID, 0, text(), this);
    }

    void CLineEdit::slotEditingFinished()
    {
        onEditingFinished();
    }

    void CLineEdit::slotTextEdited(const QString& qsText)
    {
        QString qsTextTmp = qsText;
        if (m_nNumberFormat & tku::FNF_SEGMENTED_THREE || m_nNumberFormat & tku::FNF_SEGMENTED_THREE)
        {
            qsTextTmp = getOriginalText();
            qsTextTmp = getNumberFlagText(qsTextTmp);

            r_int32 nCurPos = cursorPosition();
            setText(qsTextTmp);
            if (qsTextTmp.length() > qsText.length())
            {
                nCurPos += 1;
            }
            else if (qsTextTmp.length() < qsText.length())
            {
                nCurPos -= 1;
            }
            setCursorPosition(nCurPos);
        }
        // deliverEvent(EVT_LINEEDIT_EDITED, c_nID, 0, qsTextTmp, this);
    }

    void CLineEdit::slotTextChanged(const QString& qsText)
    {
        deliverEvent(EVT_LINEEDIT_TEXT_CHANGED, c_nID, 0, qsText, this);
        if (QLineEdit::Normal == echoMode() && m_bShowTip)
        {
            if (QString::number(toInt()) == qsText)
            {
                setToolTip(tkb::formatInt(toInt(), tku::FNF_SEGMENTED_COMMA));
            }
            else
            {
                setToolTip(qsText);
            }
        }
    }

    void CLineEdit::slotIntInvalidMinStep(r_int32)
    {
        if (m_bShowInvalidateTip)
        {
            /*QString msg;
            msg.sprintf("您输入的数据必须是 %d 的整数倍", minStep);
            CMessageTip::showTip(this, XP::ALN_LEFT | XP::ALN_BOTTOM, msg, 1);*/
        }
    }

    void CLineEdit::slotIntInvalidate(r_int32, r_int32)
    {
        if (m_bShowInvalidateTip)
        {
            //CMessageTip::showTip(this, XP::ALN_LEFT | XP::ALN_BOTTOM, formatInvalidMessage(bottom, top), 3);
        }
    }

    void CLineEdit::slotDoubleInvalidMinStep(double)
    {
        if (m_bShowInvalidateTip)
        {
            /*QString msg;
            msg.sprintf("您输入的数据必须是 %.3f 的整数倍", minStep);
            CMessageTip::showTip(this, XP::ALN_LEFT | XP::ALN_BOTTOM, msg, 1);*/
        }
    }

    void CLineEdit::slotDoubleInvalidate(double, double)
    {
        if (m_bShowInvalidateTip)
        {
            // CMessageTip::showTip(this, XP::ALN_LEFT | XP::ALN_BOTTOM, formatInvalidMessage(bottom, top), 3);
        }
    }

    void CLineEdit::slotLongLongInvalidMinStep(r_int64)
    {
        if (m_bShowInvalidateTip)
        {
            /*QString msg;
            msg.sprintf("您输入的数据必须是 %d 的整数倍", minStep);
            CMessageTip::showTip(this, XP::ALN_LEFT | XP::ALN_BOTTOM, msg, 1);*/
        }
    }

    void CLineEdit::slotLongLongInvalidate(r_int64, r_int64)
    {
        if (m_bShowInvalidateTip)
        {
            // CMessageTip::showTip(this, XP::ALN_LEFT | XP::ALN_BOTTOM, formatInvalidMessage(bottom, top), 3);
        }
    }

    bool CLineEdit::eventFilter(QObject* obj, QEvent* e)
    {
        if (obj == this && QEvent::KeyPress == e->type())
        {
            QKeyEvent* pKeyEvent = dynamic_cast<QKeyEvent*>(e);
            if (nullptr != pKeyEvent)
            {
                r_int32 nKey = pKeyEvent->key();
                r_int32 nMod = pKeyEvent->modifiers();

                if (Qt::Key_Return == nKey || Qt::Key_Enter == nKey)
                {
                    //deliverEvent(XP::EVT_FOCUS_MOVE, c_nID, true, QString::number(nKey), this);
                    if (m_bClearFocusWhenEnterPressed)
                    {
                        clearFocus();
                    }
                    return false;
                }
                else if (Qt::Key_Down == nKey)
                {
                    // deliverEvent(XP::EVT_FOCUS_MOVE, c_nID, true, QString::number(nKey), this);
                    return false;
                }
                else if (Qt::Key_Up == nKey)
                {
                    // deliverEvent(XP::EVT_FOCUS_MOVE, c_nID, false, QString::number(nKey), this);
                    return false;
                }
                else if (Qt::Key_Tab == nKey)
                {
                    // deliverEvent(XP::EVT_FOCUS_MOVE, c_nID, nMod != Qt::Key_Shift, QString::number(nKey), this);
                    // return m_bIgnoreTabKey;
                }
            }
            return false;
        }
        return QLineEdit::eventFilter(obj, e);
    }

    void CLineEdit::paintEvent(QPaintEvent* e)
    {
        /*if (nullptr != m_pImage)
        {
            QPainter painter(this);
            drawBackground(&painter, rect());
        }*/

        CEventWidgetT<QLineEdit>::paintEvent(e);

        if (this != QApplication::focusWidget() && text().isEmpty())
        {
            QPainter painter(this);
            CSimpleText tx(m_qsEmptyHintText, m_hintTextColor, m_hintTextFont);
            QSize size = tx.getSize();
            r_int32 nX = (height() - size.height()) / 2;
            tx.drawText(&painter, nX, nX, size.width(), size.height(), Qt::TextSingleLine | Qt::AlignCenter);
        }
    }

    void CLineEdit::resizeEvent(QResizeEvent* e)
    {
        CEventWidgetT<QLineEdit>::resizeEvent(e);

        resetLayout(e->size());
    }

    void CLineEdit::focusInEvent(QFocusEvent* e)
    {
        CEventWidgetT<QLineEdit>::focusInEvent(e);
        m_bFirstMousePress = true;
        if (m_bAutoSelectALL && selectedText().isEmpty())
        {
            selectAll();
        }

        // deliverEvent(EVT_LINEEDIT_FOCUS_IN, c_nID, 0, text(), this);

        if (QLineEdit::Password == echoMode() && LOBYTE(GetKeyState(VK_CAPITAL)))    // 大写锁定
        {
            // deliverEvent(EVT_LINEEDIT_CAPSLOCK, c_nID, 1, text(), this);
        }
    }

    void CLineEdit::focusOutEvent(QFocusEvent* e)
    {
        //deliverEvent(EVT_LINEEDIT_BEFORE_FOCUS_OUT, c_nID, 0, text(), this);

        QWidget* pFocusWidget = qApp->focusWidget();
        CEventWidgetT<QLineEdit>::focusOutEvent(e);
        m_bFirstMousePress = true;

        //deliverEvent(EVT_LINEEDIT_FOCUS_OUT, c_nID, 0, text(), this);

        if (QLineEdit::Password == echoMode())
        {
            // deliverEvent(EVT_LINEEDIT_CAPSLOCK, c_nID, 0, text(), this);
        }
    }

    void CLineEdit::keyPressEvent(QKeyEvent* e)
    {
        CEventWidgetT<QLineEdit>::keyPressEvent(e);

        if (tkb::isKeyReturn(e))
        {
            e->accept();
        }
    }

    void CLineEdit::keyReleaseEvent(QKeyEvent* e)
    {
        CEventWidgetT<QLineEdit>::keyReleaseEvent(e);

        if (tkb::isKeyReturn(e) && !e->isAutoRepeat())
        {
            // deliverEvent(EVT_LINEEDIT_EDITING_RETURN_RELEASED, c_nID, 0, text(), this);
        }

        if (Qt::Key_CapsLock == e->key() && QLineEdit::Password == echoMode())
        {
            if (LOBYTE(GetKeyState(VK_CAPITAL)))    // 大写锁定
            {
                // deliverEvent(EVT_LINEEDIT_CAPSLOCK, c_nID, 1, text(), this);
            }
            else
            {
                // deliverEvent(EVT_LINEEDIT_CAPSLOCK, c_nID, 0, text(), this);
            }
        }
    }

    void CLineEdit::mousePressEvent(QMouseEvent* e)
    {
        CEventWidgetT<QLineEdit>::mousePressEvent(e);

        if (m_bFirstMousePress)
        {
            if (m_bAutoSelectALL)
            {
                selectAll();
            }
            m_bFirstMousePress = false;
        }
    }

    void CLineEdit::contextMenuEvent(QContextMenuEvent* e)
    {
        QLineEdit::contextMenuEvent(e);
    }

    void CLineEdit::mouseMoveEvent(QMouseEvent* e)
    {
        if (QLineEdit::Normal == echoMode())
        {
            if (m_rtTipShow.contains(e->pos()))
            {
                setToolTip(m_qsTip);
                return;
            }
        }
        CEventWidgetT<QLineEdit>::mouseMoveEvent(e);
    }

    void CLineEdit::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        update();
    }

    void CLineEdit::scaleChanged()
    {

    }

    void CLineEdit::resetLayout(QSize size)
    {
        resetSpinVisibility();

        r_int32 nYMargin = 1;
        r_int32 nXMargin = size.width() - 1;

        r_int32 nTextRightMargin = 1;
        r_int32 nTextLeftMargin = 1;

        resetTextLeftMargin(nTextLeftMargin);
        resetTextRightMargin(nTextRightMargin);
    }

    void CLineEdit::onEditingFinished()
    {
        //通过转换 标准化字符（去掉数字前面的.）
        QString qsText = text();
        const QDoubleValidator* pDouble = dynamic_cast<const QDoubleValidator*>(validator());
        if (nullptr != pDouble && 0 == qsText.indexOf('.'))
        {
            bool bOK = false;
            double dValue = -1;
            dValue = qsText.toDouble(&bOK);
            if (bOK)
            {
                QString qsStandard = QString::number(dValue, 'f', pDouble->decimals());     //数字矫正
                if (qsStandard != text())
                {
                    setTextRs(qsStandard);
                }
            }
        }

        // 由于这个deliverEvent
        // CParameterCell::eventFilter不需要再处理CLineEdit的focusOutEvent
        // 如果要取消这个deliverEvent，需要考虑对其造成的影响
        // deliverEvent(EVT_LINEEDIT_EDITING_FINISHED, c_nID, 0, text(), this);
    }

    bool CLineEdit::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        default:
            return CEventWidgetT<QLineEdit>::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
        }
    }

    void CLineEdit::resetSpinVisibility()
    {

    }

    void CLineEdit::resetTextLeftMargin(r_int32 nLeftMargin)
    {
        QMargins m = textMargins();
        m.setLeft(nLeftMargin);
        setTextMargins(m);
    }

    void CLineEdit::resetTextRightMargin(r_int32 nRightMargin)
    {
        QMargins m = textMargins();
        m.setRight(nRightMargin);
        setTextMargins(m);
    }

    QString CLineEdit::formatInvalidMessage(r_int32 nBottom, r_int32 nTop) const
    {
        if (nBottom == nTop)
        {
            return tr("只能输入整数 ") + QString::number(nBottom);
        }
        else
        {
            if (tku::isInvalidValue<r_int32>(nTop))
            {
                return tr("请输入不小于 ") + QString::number(nBottom) + " 的整数";
            }
            else
            {
                return tr("请输入 ") + QString::number(nBottom) + " 到 " + QString::number(nTop) + " 之间的整数";
            }
        }
    }

    QString CLineEdit::formatInvalidMessage(double dBottom, double dTop) const
    {
        r_int32 nPrecision = 2;
        const QDoubleValidator* pDoubleValidator = dynamic_cast<const QDoubleValidator*>(validator());
        if (nullptr != pDoubleValidator)
        {
            nPrecision = pDoubleValidator->decimals();
        }

        QString qsNum = text();
        r_int32 nIndex = qsNum.indexOf(".");
        if (-1 != nIndex && (qsNum.length() - nIndex - 1) > nPrecision)
        {
            return QString("仅支持小数点后%1位").arg(nPrecision);
        }

        if (tku::isInvalidValue<double>(dTop))
        {
            return tr("请输入不小于 ") + tkb::formatDouble(dBottom, tkb::precisionToFlag(nPrecision)) + " 的浮点数";
        }
        else
        {
            return tr("请输入 ") + tkb::formatDouble(dBottom, tkb::precisionToFlag(nPrecision)) + " 到 " + tkb::formatDouble(dTop, tkb::precisionToFlag(nPrecision)) + " 之间的浮点数";
        }
    }

    QString CLineEdit::formatInvalidMessage(r_int64 llBottom, r_int64 llTop) const
    {
        if (llBottom == llTop)
        {
            return tr("只能输入整数 ") + QString::number(llBottom);
        }
        else
        {
            if (tku::isInvalidValue<r_int64>(llTop))
            {
                return tr("请输入不小于 ") + QString::number(llBottom) + " 的整数";
            }
            else
            {
                return tr("请输入 ") + QString::number(llBottom) + " 到 " + QString::number(llTop) + " 之间的整数";
            }
        }
    }

}