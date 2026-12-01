/****************************************************************************
 *  @brief  ：数据中心
 *  @author  hxp
 *  @date   : 2025.07.08
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKD_BUFFERIX_DATACENTER_H__
#define __TKD_BUFFERIX_DATACENTER_H__

#include <utils/Template/CAutoSingletonT.h>

namespace tkd
{
    TK_CLS_PTR_DECL(DataCenterPrivate);

    class DLL_TRANS_DATACENTER DataCenter : public tku::CAutoSingletonT<DataCenter>
    {
        TK_CLS_IMPL_DECL(DataCenterPrivate, DataCenter)
    public:
        DataCenter();
        virtual ~DataCenter();

        void init();
    private:
    };
}
#endif // __TKD_BUFFERIX_DATACENTER_H__