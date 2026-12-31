#ifndef __TKC_UI_STATUSBAR_CQUOTECONFIGDIALOG_H__
#define __TKC_UI_STATUSBAR_CQUOTECONFIGDIALOG_H__

#include <QWidget/BaseDialog/CCustomDialog.h>
#include <Client/ClientManager/CClientManager.h>
#include <Client/ClientManager/QuoteSourceTypes.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CIconButton.h>
#include <QWidget/BaseWidget/CListWidget.h>
#include <QWidget/BaseWidget/CLabel.h>

namespace tkb
{
    class CCheckBox;
    class CScrollArea;
    class CTabWidget;
    class CRadioButton;
    class CButtonGroup;
    class CTableWidget;
    class CTableWidgetItem;
    class CListWidgetItem;
    class CIconButton;
    class CWidget;
}

namespace tkc
{
    /// 行情源配置对话框
    /// 左侧服务商列表（切换查看）+ 右侧模式 tab（普通/集中）
    /// 底部选择当前激活服务商（只有激活服务商的行可连接，其余只能编辑/删除）
    class DLL_TRANS_STATUSBAR CQuoteConfigDialog : public tkb::CCustomDialog
    {
    public:
        CQuoteConfigDialog(QWidget* parent = nullptr);
        ~CQuoteConfigDialog();

    protected:
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseMoveEvent(QMouseEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;
        virtual bool eventFilter(QObject* obj, QEvent* e) override;
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 nIntParam, QString qsParam, void* pParam);

    private:
        void createUi();
        void resetLayout();
        void loadFromManager();
        void fillTable(tkb::CTableWidget* pTable, bool bCentralized,
                       const std::vector<tksc::QuoteSourceItem>& vItems,
                       r_int32 nActiveIdx, bool bCanConnect);
        void collectTable(tkb::CTableWidget* pTable, bool bCentralized,
                          std::vector<tksc::QuoteSourceItem>& vOut);
        void refreshRowStates(tkb::CTableWidget* pTable, bool bCentralized,
                              r_int32 nActiveIdx, bool bCanConnect);
        void onAddRow(bool bCentralized);
        void onDeleteRow(r_int32 nRow, bool bCentralized);
        void onEditRow(r_int32 nRow, bool bCentralized);
        void onToggleConnect(r_int32 nRow, bool bCentralized);
        void onProviderViewChanged();
        void onClose();
        void saveToManager();

        /// 计算某行的真实连接状态 (0=未连接, 1=连接中, 2=已连接)
        r_int32 computeRowConnState(r_int32 nRow, bool bCentralized);
        /// 刷新所有表格的连接状态列 + 操作列按钮 (由 net 层信号驱动)
        void refreshConnectionStatus();

        /// 弹出行情源编辑对话框 (统一样式)
        /// @param bCentralized 集中行情模式 (显示用户名/密码字段)
        /// @param strName/strHost/strPort/strUser/strPwd 输入默认值 + 输出编辑结果
        /// @return true 用户确认; false 用户取消
        bool showEditDialog(bool bCentralized,
                            QString& strName, QString& strHost, QString& strPort,
                            QString& strUser, QString& strPwd);

        enum { ID_BTN_CLOSE = 0, ID_BTN_CLOSE_BOTTOM };
        // 地址与端口合并显示为 "host:port" 单列; 集中行情不再显示密码列 (密码仍存储于内部)
        enum NormalCol      { COL_N_NAME=0, COL_N_ADDR, COL_N_STATUS, COL_N_OP, COL_N_COUNT };
        enum CentralizedCol { COL_C_NAME=0, COL_C_ADDR, COL_C_USER, COL_C_STATUS, COL_C_OP, COL_C_COUNT };

        tkb::CIconButton*        m_pBtnClose;
        tkb::CWidget*             m_pTitleBar;
        tkb::CListWidget*           m_pProviderList;     // 左侧：切换查看服务商
        tkb::CButtonGroup*          m_pProviderGroup;    // 底部：选当前激活服务商
        tkb::CTabWidget*            m_pModeTabs;
        tkb::CTableWidget*       m_pNormalTable;
        tkb::CTableWidget*       m_pCentralizedTable;
        tkb::CPushButton*          m_pBtnAddNormal;
        tkb::CPushButton*          m_pBtnAddCentralized;

        std::vector<tksc::QuoteSourceItem>  m_normalSources;
        std::vector<tksc::QuoteSourceItem>  m_centralizedSources;
        r_int32 m_nActiveNormal, m_nActiveCentralized, m_nActiveProvider;
        bool m_bSyncing, m_bDragging;
        QPoint m_dragStartPoint;

        // ── 市场订阅面板 (右侧独立区域) ──
        QWidget* createMarketSubscriptionPanel(QWidget* pParent);
        void refreshMarketSubscription();
        void saveMarketSubscription();
        std::vector<tksc::MarketSelectionItem> m_marketItems;
        tkb::CScrollArea*            m_pMarketScroll;
        QWidget*                m_pMarketContent;
        std::vector<tkb::CCheckBox*> m_marketChecks;
        tkb::CPushButton*          m_pBtnSaveMarkets;
    };
}

#endif
