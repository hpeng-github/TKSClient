/****************************************************************************
 *  @brief  ：常规tab页
 *  @author  hxp
 *  @date   : 2025.03.17
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CGENERALTABCONTROL_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CGENERALTABCONTROL_H__

#include <utils_ui/commonDef.h>
#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CGeneralTabPagePrivate);
    TK_CLS_PTR_DECL(CGeneralTabControlPrivate);

    /**
     * 单个tab页
     */
    class DLL_TRANS_CUSTOMWIDGET CGeneralTabPage : public CWidget
    {
        TK_CLS_IMPL_DECL(CGeneralTabPagePrivate, CWidget);
    public:
        explicit CGeneralTabPage(EAligns aligns, QWidget* parent = nullptr);
        virtual ~CGeneralTabPage();

        void setWidget(QWidget* pWidget);
        QWidget* widget();

        void setID(int nID);
        int id() const;

        void moveTab(int nLeft);
        int tabLeft() const;

        void setText(const QString& qsText);
        void setTextColor(tkb::EThemeColor color);
        void setHeaderSpace(int nLeftSpace, int nTopSpace, int nRightSpace, int nBottomSpace);
        void setWidgetSpace(int nLeftSpace, int nTopSpace, int nRightSpace, int nBottomSpace);

        int tabWidth() const;
        int tabHeight() const;

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void resetLayout(QSize size) override;

        QRect getTabHeaderRect() const;
    };


    /**
     * tab页切换
     */
    class DLL_TRANS_CUSTOMWIDGET CGeneralTabControl : public CWidget
    {
        TK_CLS_IMPL_DECL(CGeneralTabControlPrivate, CWidget);
    public:
        explicit CGeneralTabControl(QWidget* parent = nullptr);
        ~CGeneralTabControl();

        void addTabPage(CGeneralTabPage* pPage);
        void insertTabPage(int idx, CGeneralTabPage* pPage);
        void removeTabPage(int idx);
        void removeTabPage(CGeneralTabPage* pPage);

        void setCurrentTab(int idx);
        void setTabHeaderSpace(int nSpace);
        void setHeaderSpace(int nLeftSpace, int nTopSpace, int nRightSpace, int nBottomSpace);
        void setWidgetSpace(int nLeftSpace, int nTopSpace, int nRightSpace, int nBottomSpace);

        int count();
        int index();
        CGeneralTabPage* page(int idx);
        CGeneralTabPage* createPage(const QString& qsName, QWidget* pWidget, int nHSpace = 12, int nVSpace = 6);

    protected:
        virtual void resetLayout(QSize sz) override;

        void resetTabHeader();
    };
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CGENERALTABCONTROL_H__

