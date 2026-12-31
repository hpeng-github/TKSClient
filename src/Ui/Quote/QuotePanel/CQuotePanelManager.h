/****************************************************************************
 *  @brief  ：行情主界面 — StackWidget 管理主合约列表/K线详情两个同级页面
 *  @author  hxp
 *  @date   : 2025.03.23
 *  @notices：
 *     - 3.0：(2026-11-30) StackWidget 架构重构
 *         page0: 主合约列表 (CQuoteStockListPanel, 含底部分类栏)
 *         page1: K线详情 (CQuoteChartPanel, 含底部简表菜单栏)
 *         双击合约切到 page1, ESC 返回 page0
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_CQUOTEPANELMANAGER_H__
#define __TKC_UI_QUOTEPANEL_CQUOTEPANELMANAGER_H__

#include <Ui/BasePanel/IBasePanelManager.h>
#include <quoter/SecurityCategory.h>

namespace tkb
{
    class CDockArea;
    class CStackedWidget;
}

namespace tkc
{
    // 前置声明
    class CQuoteStockListPanel;
    class CQuoteChartPanel;

    class DLL_TRANS_QUOTEPANEL CQuotePanelManager : public tkc::IBasePanelManager
    {
    public:
        CQuotePanelManager(QWidget* parent = nullptr);
        virtual ~CQuotePanelManager();

        /// 全局搜索选中合约后, 从外部跳转到该合约的明细视图
        void showDetail(r_uint64 uKey, const std::string& strMarket = "");

        /// 状态栏点击: 切到主合约列表 (所有股票)
        void switchToMainList();

        /// 状态栏点击: 切到自选合约列表
        void switchToWatchlist();

        /// 设置来源菜单 (ESC 时返回到此菜单)
        void setSourceMenu(r_int32 nMenuID) { m_nSourceMenuID = nMenuID; }

        /// 当前是否在 K 线详情模式
        bool isInDetailMode() const { return m_bDetailMode; }

    protected:
        virtual void keyPressEvent(QKeyEvent* e) override;
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam);

        void createUi();
        void ensureStockListPanel();   // 懒创建主合约列表页
        void enterDetailMode(r_uint64 uKey, const std::string& strMarket);
        void exitDetailMode();

    private:
        tkb::CStackedWidget*                        m_pStackedWidget;
        CQuoteStockListPanel*                       m_pStockListPanel;     // page0 (懒创建)
        CQuoteChartPanel*                           m_pChartPanel;         // page1
        tkb::CDockArea*                             m_pCenterArea;
        bool                                        m_bDetailMode;
        bool                                        m_bStockListCreated;   // page0 是否已创建
        r_int32                                     m_nSourceMenuID;  // ESC 返回的来源菜单
    }; // class CQuotePanelManager
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CQUOTEPANELMANAGER_H__
