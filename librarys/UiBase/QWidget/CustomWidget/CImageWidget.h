#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CIMAGEWIDGET_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CIMAGEWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    // 前项声明
    class CJiuGongImage;

    class DLL_TRANS_CUSTOMWIDGET CImageWidget : public CWidget
    {
    public:
        CImageWidget(r_int32 nID, const QString& qsImageName, QWidget* parent = nullptr);
        CImageWidget(r_int32 nID, const QString& qsImageName, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2, QWidget* parent = nullptr);
        virtual ~CImageWidget();

        void setImage(const QString& qsImageName);
        void setImage(const QString& qsImageName, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2);
        void setPixmap(QPixmap pixmap);

        void setClickable(bool bClickable);

    protected:
        void leaveEvent(QEvent* e);
        void enterEvent(QEnterEvent* e);
        void paintEvent(QPaintEvent* e);
        void mousePressEvent(QMouseEvent* e);

        r_int32                                 c_nID;
        bool                                m_bClickable;
        CJiuGongImage*                      m_pImage;
    };
}
#endif