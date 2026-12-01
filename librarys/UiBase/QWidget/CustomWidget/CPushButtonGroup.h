/**
  *  单选按钮组, 点击选中，其它自动弹起
 **/

#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CPUSHBUTTONGROUP_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CPUSHBUTTONGROUP_H__

#include <QWidget/BaseWidget/CWidgetList.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CPushButtonGroupPrivate)

    TK_CLS_ADV_DECL(CPushButton)
    TK_CLS_ADV_DECL(CToolButton)
    TK_CLS_ADV_DECL(CIconButton)

    class DLL_TRANS_CUSTOMWIDGET CPushButtonGroup : public CWidgetList
    {
        TK_CLS_IMPL_DECL(CPushButtonGroupPrivate, CWidgetList)
    public:
        CPushButtonGroup(Qt::Orientation ott, int nSpace, QWidget* parent = nullptr);
        CPushButtonGroup(Qt::Orientation ott, int nSpace, EThemeColor backgroundColorKey, QWidget* parent = nullptr);
        CPushButtonGroup(Qt::Orientation ott, int nSpace, const char* const qsImageFileName, int nXSplit1, int nXSplit2, int nYSplit1, int nYSplit2, QWidget* parent);

        virtual void setCheckedByID(int nID);
        virtual void setVisibleByID(int nID, bool bVisible);

        int checkedButton() const;
        void addPushButton(CPushButton* pBtn, bool bStretch = true);
        void addToolButton(CToolButton* pBtn, bool bStretch = true);
        void addSvgPushButton(CIconButton* pBtn, bool bStretch = true);
        void setBackgroundColorKey(EThemeColor eThemeColor);

    protected:
        virtual bool handleEvent(int nEventID, int nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual void paintEvent(QPaintEvent* e) override;
    }; // CPushButtonGroup
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CPUSHBUTTONGROUP_H__
