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
        CPushButtonGroup(Qt::Orientation ott, r_int32 nSpace, QWidget* parent = nullptr);
        CPushButtonGroup(Qt::Orientation ott, r_int32 nSpace, EThemeColor backgroundColorKey, QWidget* parent = nullptr);
        CPushButtonGroup(Qt::Orientation ott, r_int32 nSpace, const char* const qsImageFileName, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2, QWidget* parent);

        virtual void setCheckedByID(r_int32 nID);
        virtual void setVisibleByID(r_int32 nID, bool bVisible);

        r_int32 checkedButton() const;
        void addPushButton(CPushButton* pBtn, bool bStretch = true);
        void addToolButton(CToolButton* pBtn, bool bStretch = true);
        void addSvgPushButton(CIconButton* pBtn, bool bStretch = true);
        void setBackgroundColorKey(EThemeColor eThemeColor);

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual void paintEvent(QPaintEvent* e) override;
    }; // CPushButtonGroup
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CPUSHBUTTONGROUP_H__
