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
        CImageWidget(int nID, const QString& qsImageName, QWidget* parent = nullptr);
        CImageWidget(int nID, const QString& qsImageName, int nXSplit1, int nXSplit2, int nYSplit1, int nYSplit2, QWidget* parent = nullptr);
        virtual ~CImageWidget();

        void setImage(const QString& qsImageName);
        void setImage(const QString& qsImageName, int nXSplit1, int nXSplit2, int nYSplit1, int nYSplit2);
        void setPixmap(QPixmap pixmap);

        void setClickable(bool bClickable);

    protected:
        void leaveEvent(QEvent* e);
        void enterEvent(QEnterEvent* e);
        void paintEvent(QPaintEvent* e);
        void mousePressEvent(QMouseEvent* e);

        int                                 c_nID;
        bool                                m_bClickable;
        CJiuGongImage*                      m_pImage;
    };
}
#endif