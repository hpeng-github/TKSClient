#include "CKLineSwitcherWidget.h"
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CIconButton.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/CustomWidget/CPushButtonGroup.h>
#include <UiResource/CThemeManager.h>
#include <QPainter>
#include <UiEvent/eventDef.h>
#include <DataCenter/CWatchlistManager.h>
#include <DataCenter/CInstrumentCenter.h>
#include <quoter/QuoteFunc.h>

namespace tkb
{
    enum EKLineIndexID
    {
        ID_BTN_TUCK_LEFT,           // 收起
        ID_BTN_LINE_TIME_CHART,     // 分时
        ID_BTN_LINE_DAY,            // 日线
        ID_BTN_LINE_1_MINUTE,       // 1分钟线
        ID_BTN_LINE_5_MINUTE,       // 5分钟线
        ID_BTN_LINE_15_MINUTE,      // 15分钟线
        ID_BTN_LINE_30_MINUTE,      // 30分钟线
        ID_BTN_LINE_60_MINUTE,      // 60分钟线
        ID_BTN_LINE_WEEKS,          // 周线
        ID_BTN_LINE_MONTHS,         // 月线
        ID_BTN_ADD_FAVORITE,        // 加入自选
        ID_BTN_AI,                  // AI 助手
    };

    /************************************************************************/
    /* class CKLineSwitcherWidgetPrivate                                    */
    /************************************************************************/
    class CKLineSwitcherWidgetPrivate
    {
    public:
        CKLineSwitcherWidgetPrivate(CKLineSwitcherWidget* _this)
            : impl(_this)
            , m_pMainWidgetList(nullptr)
            , m_pButtonGroup(nullptr)
            , m_pBtnAddFavorite(nullptr)
        {

        }

        CKLineSwitcherWidget*                               impl;
        tkb::CWidgetList*                                   m_pMainWidgetList;
        tkb::CPushButtonGroup*                              m_pButtonGroup;
        tkb::CPushButton*                                   m_pBtnAddFavorite;
        tks::CInstrumentDetailPtr                           m_ptrIns;
    };


    /************************************************************************/
    /* class CKLineSwitcherWidget                                           */
    /************************************************************************/
    CKLineSwitcherWidget::CKLineSwitcherWidget(QWidget* parent /*= nullptr*/)
    {
        impl = boost::make_shared<CKLineSwitcherWidgetPrivate>(this);

        setFixedHeight(34);
        setBackgroundColor(tkb::CLR_Quote_Strip);
        createUi();
    }

    CKLineSwitcherWidget::~CKLineSwitcherWidget()
    {

    }

    void CKLineSwitcherWidget::setInstrument(const tks::CInstrumentDetailPtr& ptrIns)
    {
        impl->m_ptrIns = ptrIns;
        // 更新按钮文本和颜色为实际 watchlist 状态
        if (impl->m_pBtnAddFavorite && ptrIns)
        {
            r_uint64 uKey = tkq::stockHash(ptrIns->m_stock.m_strExchangeID,
                                           ptrIns->m_stock.m_strInstrumentID);
            bool bInWatch = (uKey != 0) && tkd::CWatchlistManager::instance()->contains(uKey);
            updateFavoriteButtonState(bInWatch);
        }
    }

    void CKLineSwitcherWidget::updateFavoriteButtonState(bool bInWatch)
    {
        if (!impl->m_pBtnAddFavorite)
            return;

        // 文本: 未加入 → "☆ 加入自选", 已加入 → "★ 取消自选"
        impl->m_pBtnAddFavorite->setText(bInWatch ? QString::fromUtf8("★ 取消自选")
                                                   : QString::fromUtf8("☆ 加入自选"));

        // 文字颜色: 未加入 → 金黄(MA5 #FACC15), 已加入 → 灰(TabInactive #9AA3B5)
        tkb::CPushButton::CButtonColor txtFav(
            tkb::CLR_Quote_MA5,          // 正常: 金黄
            tkb::CLR_Quote_MA5,          // 悬停: 金黄
            tkb::CLR_Quote_MA5,          // 选中: 金黄
            tkb::CLR_TXT_DisableNormal   // 禁用
        );
        tkb::CPushButton::CButtonColor txtActive(
            tkb::CLR_Quote_TabInactive,  // 正常: 灰
            tkb::CLR_Price_Flat,         // 悬停: 浅灰
            tkb::CLR_Quote_TabInactive,  // 选中: 灰
            tkb::CLR_TXT_DisableNormal   // 禁用
        );
        impl->m_pBtnAddFavorite->setTextColorKey(bInWatch ? txtActive : txtFav);
    }

    void CKLineSwitcherWidget::paintEvent(QPaintEvent* e)
    {
        Super::paintEvent(e);

        QPainter painter(this);
        painter.setPen(QPen(TK_CLR(tkb::CLR_Quote_SepLight), 1));
        painter.drawLine(0, height() - 1, width(), height() - 1);
    }

    bool CKLineSwitcherWidget::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        if (nEventID == EVT_PUSH_BUTTON_CLICKED)
        {
            return handleButtonClicked(nSenderID, uIntParam, qsParam, pParam);
        }
        return Super::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CKLineSwitcherWidget::handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam)
    {
        if (nSenderID == ID_BTN_ADD_FAVORITE)
        {
            r_uint64 uKey = 0;
            if (impl->m_ptrIns)
                uKey = tkq::stockHash(impl->m_ptrIns->m_stock.m_strExchangeID,
                                      impl->m_ptrIns->m_stock.m_strInstrumentID);

            bool bInWatch = (uKey != 0) && tkd::CWatchlistManager::instance()->contains(uKey);

            // 直接操作 WatchlistManager (不依赖事件链, 确保 StatusBar 等订阅者收到信号)
            if (uKey != 0)
            {
                if (bInWatch)
                    tkd::CWatchlistManager::instance()->removeStock(uKey);
                else
                    tkd::CWatchlistManager::instance()->addStock(uKey);
            }

            // 更新按钮为切换后的新状态
            updateFavoriteButtonState(!bInWatch);

            // 同时发事件通知其他 UI 组件 (如报价列表刷新)
            deliverEvent(tkb::EVT_QUOTE_FAVORITE_TOGGLE, ID_BTN_ADD_FAVORITE,
                         uKey, bInWatch ? QStringLiteral("0") : QStringLiteral("1"), pParam);
            return true;
        }

        // AI 助手按钮：向上传递事件，由 K线详情页 (CQuoteChartPanel) 切换 AI 面板
        if (nSenderID == ID_BTN_AI)
        {
            deliverEvent(tkb::EVT_QUOTE_KLINE_AI_TOGGLE, nSenderID, uIntParam, qsParam, pParam);
            return true;
        }

        // 周期按钮：向上传递事件，由 CKLineMainWidget 处理切换
        if (nSenderID == ID_BTN_LINE_TIME_CHART || nSenderID == ID_BTN_LINE_DAY)
        {
            deliverEvent(EVT_PUSH_BUTTON_CLICKED, nSenderID, uIntParam, qsParam, pParam);
            return true;
        }

        return true;
    }

    void CKLineSwitcherWidget::createUi()
    {
        impl->m_pMainWidgetList = new tkb::CWidgetList(Qt::Horizontal, this);
        impl->m_pMainWidgetList->setSpacing(4);
        impl->m_pMainWidgetList->setMargin(8, 4, 8, 4);
        impl->m_pMainWidgetList->setBackgroundColor(tkb::CLR_Quote_Strip);

        // 按钮组
        impl->m_pButtonGroup = new tkb::CPushButtonGroup(Qt::Horizontal, 6, impl->m_pMainWidgetList);
        impl->m_pButtonGroup->setBackgroundColor(tkb::CLR_Quote_Strip);

        // 按钮背景4态颜色
        tkb::CPushButton::CButtonColor btnColor(
            tkb::CLR_Quote_Strip,       // 正常背景 (与容器同色，视觉透明)
            tkb::CLR_Quote_Hover,       // 悬停背景 #1A2536
            tkb::CLR_Quote_Hover,       // 选中背景 (深色面板专用)
            tkb::CLR_Quote_Strip        // 禁用背景 (与容器同色，视觉透明)
        );

        // 按钮文字4态颜色
        tkb::CPushButton::CButtonColor txtColor(
            tkb::CLR_Quote_TabInactive, // 正常文字 #9AA3B5
            tkb::CLR_Price_Flat,        // 悬停文字 #CBD5E1
            tkb::CLR_Quote_TabActive,   // 选中文字 #60A5FA
            tkb::CLR_TXT_DisableNormal  // 禁用文字
        );

        // 收起按钮
        tkb::CIconButton* pBtnTuckLeft = new tkb::CIconButton(ID_BTN_TUCK_LEFT, tkb::IMG_QuotePackUp, "", impl->m_pButtonGroup);
        pBtnTuckLeft->setToolTip(QString::fromUtf8("收起"));
        pBtnTuckLeft->setFixedSize(30, 26);
        // 深色背景上不能用默认的日间黑色图标, 与周期按钮文字同色
        pBtnTuckLeft->setIconColor(tkb::CLR_Quote_TabInactive);
        pBtnTuckLeft->setButtonColor(btnColor);
        impl->m_pButtonGroup->addPushButton(pBtnTuckLeft, false);

        // 周期按钮 - 只显示已启用的周期，未开放的暂不创建（避免占位挤占空间）
        addButton(ID_BTN_LINE_TIME_CHART, QString::fromUtf8("分时"), true);
        addButton(ID_BTN_LINE_DAY, QString::fromUtf8("日线"), true);

        // 按钮组加入主容器 (固定，左侧) — 必须设固定宽度，否则插入时 width()=0 导致布局异常
        // 宽度 = 收起(30) + spacing(6) + 分时(44) + spacing(6) + 日线(44) = 130
        impl->m_pButtonGroup->setFixedWidth(130);
        impl->m_pMainWidgetList->addFixedWidget(impl->m_pButtonGroup, tkb::WAC_FILL);

        // 确保分时按钮默认选中 (addPushButton 可能重置 checked 状态)
        impl->m_pButtonGroup->setCheckedByID(ID_BTN_LINE_TIME_CHART);

        // 弹性空间
        impl->m_pMainWidgetList->addStretchSpace(1);

        // 加入自选 切换按钮 (右侧) — 初始金色, 加入后变灰
        impl->m_pBtnAddFavorite = new tkb::CPushButton(ID_BTN_ADD_FAVORITE, impl->m_pMainWidgetList);
        impl->m_pBtnAddFavorite->setText(QString::fromUtf8("☆ 加入自选"));
        impl->m_pBtnAddFavorite->setFixedSize(100, 26);
        impl->m_pBtnAddFavorite->setButtonColor(btnColor);
        // 金黄文字 (未加入自选时的初始颜色)
        tkb::CPushButton::CButtonColor txtFavColor(
            tkb::CLR_Quote_MA5,          // 正常: 金黄 #FACC15
            tkb::CLR_Quote_MA5,          // 悬停: 金黄
            tkb::CLR_Quote_MA5,          // 选中: 金黄
            tkb::CLR_TXT_DisableNormal   // 禁用
        );
        impl->m_pBtnAddFavorite->setTextColorKey(txtFavColor);
        impl->m_pBtnAddFavorite->setButtonDownStyle(tkb::CPushButton::BDS_DOWNUP);
        impl->m_pMainWidgetList->addFixedWidget(impl->m_pBtnAddFavorite, tkb::WAC_FILL);

        // AI 助手按钮 (右侧, 加入自选右边) — 带 AI 图标
        tkb::CPushButton* pBtnAi = new tkb::CPushButton(ID_BTN_AI, impl->m_pMainWidgetList);
        pBtnAi->setText(QString::fromUtf8("AI 助手"));
        pBtnAi->setToolTip(QString::fromUtf8("AI 助手"));
        pBtnAi->setFixedSize(84, 26);
        pBtnAi->setButtonColor(btnColor);
        pBtnAi->setTextColorKey(txtColor);
        // 4 态图标(正常/悬停/选中/禁用), 颜色与文字状态一致
        pBtnAi->setIcon(QStringLiteral(":/ai_widget/image/svg/AiWidget/tk_img_ai_btn.svg"), tkb::PIA_BEFORE_TEXT, 4);
        impl->m_pMainWidgetList->addFixedWidget(pBtnAi, tkb::WAC_FILL);

        // 底部留1px给边框线
        setInnerStretchWidget(impl->m_pMainWidgetList, 0, 0, 0, 1);
    }

    void CKLineSwitcherWidget::addButton(r_int32 nID, const QString& qsName, bool bEnabled /*= true*/)
    {
        // 按钮背景4态颜色
        tkb::CPushButton::CButtonColor btnColor(
            tkb::CLR_Quote_Strip,       // 正常背景 (与容器同色，视觉透明)
            tkb::CLR_Quote_Hover,       // 悬停背景 #1A2536
            tkb::CLR_Quote_Hover,       // 选中背景 (深色面板专用)
            tkb::CLR_Quote_Strip        // 禁用背景 (与容器同色，视觉透明)
        );

        // 按钮文字4态颜色
        tkb::CPushButton::CButtonColor txtColor(
            tkb::CLR_Quote_TabInactive, // 正常文字 #9AA3B5
            tkb::CLR_Price_Flat,        // 悬停文字 #CBD5E1
            tkb::CLR_Quote_TabActive,   // 选中文字 #60A5FA
            tkb::CLR_TXT_DisableNormal  // 禁用文字
        );

        tkb::CPushButton* pBtn = new tkb::CPushButton(nID, impl->m_pButtonGroup);
        pBtn->setText(qsName);
        pBtn->setFixedSize(44, 26);
        pBtn->setButtonColor(btnColor);
        pBtn->setTextColorKey(txtColor);
        impl->m_pButtonGroup->addPushButton(pBtn, true);  // checkable=true

        // 分时按钮默认选中
        if (nID == ID_BTN_LINE_TIME_CHART)
            pBtn->setChecked(true);

        if (!bEnabled)
        {
            pBtn->setEnabled(false);
            pBtn->setToolTip(QString::fromUtf8("暂未开放"));
        }
    }

}
