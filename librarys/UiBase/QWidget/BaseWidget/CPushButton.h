#ifndef __TKB_LIBRARY_BASEWIDGET_CPUSHBUTTON_H__
#define __TKB_LIBRARY_BASEWIDGET_CPUSHBUTTON_H__

#include <QtWidgets/qpushbutton.h>
#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonDef.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IBackgroundPainter.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    // 前向声明
    class CNStateGridImage;

    class DLL_TRANS_BASEWIDGET CPushButton : public CEventWidgetT<QPushButton>, public IUiResourceHandler, public INStateGridPainter
    {
    public:
        // 按钮图标下标
        typedef enum EPushButtonImageIndex
        {
            BII_NORMAL = 0,
            BII_HOVER,
            BII_DOWN,
            BII_DISABLED,
            _C_BII_COUNT,
        }EButtonIndex;

        //按钮状态
        typedef enum EPushButtonStatus
        {
            TPS_NORMAL = 0,
            TPS_HOVER,
            TPS_CHECKEDHOVER,
            TPS_DOWN,
            TPS_CHECKED,
            TPS_DISABLED,
            _C_TPS_STATUS_COUNT
        }EButtonStatus;

        // 按钮按下状态
        typedef enum EPushButtonDownStyle
        {
            BDS_NORMAL,     // 每次点击，松开鼠标就抬起（默认）
            BDS_DOWNUP,     // 每次点击，松开鼠标不抬起，再次点击后抬起
            BDS_DOWN,       // 每次点击，松开鼠标不抬起，再次点击也维持现状
        }EDownStyle;

        // 按钮4态
        typedef struct CButton4StatusColor
        {
            EThemeColor m_normalKey;
            EThemeColor m_hoverKey;
            EThemeColor m_pressKey;
            EThemeColor m_disableKey;

            CButton4StatusColor(EThemeColor normal, EThemeColor hover, EThemeColor press, EThemeColor disable)
            {
                m_normalKey = normal;
                m_hoverKey = hover;
                m_pressKey = press;
                m_disableKey = disable;
            }
        }CButtonColor;

        Q_OBJECT
    public:
        // 构造函数 - 固定大小按钮
        CPushButton(r_int32 nID, QWidget* parent = nullptr);
        CPushButton(r_int32 nID, EThemeImage eImage, QWidget* parent = nullptr);
        CPushButton(r_int32 nID, const QString& qsImgFile, QWidget* parent = nullptr);
        CPushButton(r_int32 nID, const QString& qsImgFile, const CButtonColor& color, QWidget* parent = nullptr);
        CPushButton(r_int32 nID, const QString& qsImgFile, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2, QWidget* parent = nullptr);
        virtual ~CPushButton();

        virtual void setChecked(bool bChecked);

        virtual QSize minimumSizeHint()virtual const;

        r_int32 id() const;

        void clearIcon(); // 清除图标
        void setIcon(QIcon icon); // 设置图标
        void setIcon(const QString& qsIconFile, EIconAlign align = PIA_BEFORE_TEXT, r_int32 nTextIconSpace = 5); // 设置图标

        void setImage(const QString& qsImgFile); // 设置背景图(大小不变按钮)
        void setJiuGongImage(const QString& qsImgFile); // 替换背景图(大小可变按钮，拉伸参数不变)
        void setJiuGongImageImpl(const QString& qsImgFile, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2); // 设置背景图(大小可变按钮，同时设置拉伸参数)
        void setJiuGongImageImpl(const QString& qsImgFile, const QList<r_int32>& XSplitList, const QList<r_int32>& YSplitList);
        void setTextFontKey(EThemeFont eThemeFont);
        void setButtonColor(const CButtonColor& color); // 替换按钮4态
        void setTextColorKey(const CButtonColor& color); // 设置文本4态颜色
        void setButtonDownStyle(EDownStyle eDownStyle); // 设置按钮按下逻辑
        void setRadius(r_int32 nRadius); // 设置圆角半径（0=直角）

        r_int32 getMinWidth() const;

        EThemeColor getTextColor() const;
        EThemeColor getTextShadowColor() const;

        CPushButton::EButtonStatus getButtonStatus() const;

    protected Q_SLOTS:
        void slotClicked(bool bClicked);
        void slotToggled(bool bToggled);

    protected:
        virtual void paintEvent(QPaintEvent* e) override;

        virtual void leaveEvent(QEvent* e) override;
        virtual void mouseMoveEvent(QMouseEvent* e) override;
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;

    protected:
        void drawVertical(QPainter* painter);
        void drawHorizontal(QPainter* painter);

        bool showUnderline() const;

        QSize getLkSize() const;
        QColor getStatusColor() const;
        EButtonIndex getImageIndex() const;

        const r_int32                                      c_nID;
        r_int32                                            m_nTextDirection;// 文字方向
        bool                                           m_bLeftPressed;  // 鼠标左键按下
        QString                                        m_qsImagFile;    // 背景图片名
        CSpaceInfo                                     m_marginInfo;    // 文本矩形四周边距
        EDownStyle                                     m_eDownStyle;    // 按钮按下状态
        EIconAlign                                     m_iconAlign;     // 按钮图标对齐方式
        CButtonColor*                                  m_p4StatusColor; // 按钮的4态

        // 图标
        r_int32                                            m_nTextIconSpace;  // 文本和按钮的间距
        QPoint                                         m_iconOrTextStartPoint;
        EButtonStatus                                  m_eStatus;       // 当前按钮状态
        CNStateImage*                                  m_pImgIcon;        // 按钮图标

        // 下划线
        r_int32                                            m_nLineWidth;           // 文本下划线宽度
        r_int32                                            m_nLineTextSpace;       // 文本和下划线间距

        double                                         m_dLastClick;                        // 最后一次点击时间
        EThemeFont                                     m_fontKey;                           // 文本字体
        r_int32                                            m_nRadius;                           // 圆角半径（0=直角）

    private:
        virtual void init();

        EThemeColor                                    m_aryTextColors[_C_BII_COUNT];     // 文本各态颜色key
        EThemeColor                                    m_aryShadowColors[_C_BII_COUNT];   // 阴影文本各态颜色key
    };
}
#endif