/*
 *  行情面板 - 左侧导航树（市场/板块/自选）
 *  @since：  2026-11-11
 */

#ifndef __TKC_UI_QUOTE_CQUOTENAVTREEPANEL_H__
#define __TKC_UI_QUOTE_CQUOTENAVTREEPANEL_H__

#include <QWidget/DockWidget/IDockableWidget.h>

namespace tkb
{
    class CTreeWidget;
}

namespace tkc
{
    // 前项声明
    class DLL_TRANS_QUOTEPANEL CQuoteNavTreePanel : public tkb::IDockableWidget
    {
    public:
        CQuoteNavTreePanel(QWidget* parent = nullptr);
        virtual ~CQuoteNavTreePanel();

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();

    private:
        tkb::CTreeWidget*                           m_pNavTree;
    }; // class CQuoteNavTreePanel
} // namespace tkc
#endif // __TKC_UI_QUOTE_CQUOTENAVTREEPANEL_H__
