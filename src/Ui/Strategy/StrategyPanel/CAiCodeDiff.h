#ifndef __TKC_UI_STRATEGY_CAICODEDIFF_H__
#define __TKC_UI_STRATEGY_CAICODEDIFF_H__

namespace tkc
{
    // 单行差异类型
    struct SDiffLine
    {
        enum EType { Unchanged, Added, Removed };
        EType     eType;
        QString   qsText;
        r_int32   nOldLine;    // 0-based, -1 if added
        r_int32   nNewLine;    // 0-based, -1 if removed
    };

    // 差异块 (hunk) — 一组连续变更 + 上下文行
    struct SDiffHunk
    {
        r_int32                 nStartIndex;  // 在完整 diff 中的起始索引
        r_int32                 nEndIndex;    // 结束索引 (inclusive)
        bool                    bAccepted;
        bool                    bRejected;
    };

    // 代码差异计算器 — 基于 LCS 的逐行 diff
    class CAiCodeDiff
    {
    public:
        CAiCodeDiff();
        ~CAiCodeDiff();

        // 计算两段文本的差异
        void compute(const QString& qsOld, const QString& qsNew);

        // 完整 diff 行 (含 unchanged 行)
        const QVector<SDiffLine>& lines() const { return m_vLines; }

        // 差异块列表
        const QVector<SDiffHunk>& hunks() const { return m_vHunks; }

        // 获取某个 hunk 的行数据
        QVector<SDiffLine> hunkLines(r_int32 nIndex) const;

        // 根据各 hunk 的 accept/reject 状态构建合并后的代码
        QString mergedCode() const;

        // 是否有变更
        bool hasChanges() const;

        // 待决定的 hunk 数量
        r_int32 pendingCount() const;

        // 全部接受 / 全部拒绝
        void acceptAll();
        void rejectAll();

        // 接受 / 拒绝单个 hunk
        void acceptHunk(r_int32 nIndex);
        void rejectHunk(r_int32 nIndex);

        // 是否所有 hunk 都已决定
        bool allDecided() const;

    private:
        QVector<SDiffLine>   m_vLines;   // 完整 diff (含 unchanged)
        QVector<SDiffHunk>   m_vHunks;   // 变更块列表
    };
}

#endif // __TKC_UI_STRATEGY_CAICODEDIFF_H__
