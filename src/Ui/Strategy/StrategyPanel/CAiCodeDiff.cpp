#include "CAiCodeDiff.h"
#include <vector>
#include <algorithm>

namespace tkc
{
    static const r_int32 DIFF_CONTEXT_LINES = 3;

    CAiCodeDiff::CAiCodeDiff()
    {
    }

    CAiCodeDiff::~CAiCodeDiff()
    {
    }

    void CAiCodeDiff::compute(const QString& qsOld, const QString& qsNew)
    {
        m_vLines.clear();
        m_vHunks.clear();

        QStringList oldLines = qsOld.split('\n');
        QStringList newLines = qsNew.split('\n');

        r_int32 m = static_cast<r_int32>(oldLines.size());
        r_int32 n = static_cast<r_int32>(newLines.size());

        // 边界情况: 其中一方为空
        if (m == 0 && n == 0)
            return;

        if (m == 0)
        {
            for (r_int32 j = 0; j < n; ++j)
            {
                SDiffLine line;
                line.eType = SDiffLine::Added;
                line.qsText = newLines[j];
                line.nOldLine = -1;
                line.nNewLine = j;
                m_vLines.push_back(line);
            }
            SDiffHunk hunk;
            hunk.nStartIndex = 0;
            hunk.nEndIndex = n - 1;
            hunk.bAccepted = false;
            hunk.bRejected = false;
            m_vHunks.push_back(hunk);
            return;
        }

        if (n == 0)
        {
            for (r_int32 i = 0; i < m; ++i)
            {
                SDiffLine line;
                line.eType = SDiffLine::Removed;
                line.qsText = oldLines[i];
                line.nOldLine = i;
                line.nNewLine = -1;
                m_vLines.push_back(line);
            }
            SDiffHunk hunk;
            hunk.nStartIndex = 0;
            hunk.nEndIndex = m - 1;
            hunk.bAccepted = false;
            hunk.bRejected = false;
            m_vHunks.push_back(hunk);
            return;
        }

        // LCS DP 表
        std::vector<std::vector<r_int32> > dp(m + 1, std::vector<r_int32>(n + 1, 0));
        for (r_int32 i = 1; i <= m; ++i)
        {
            for (r_int32 j = 1; j <= n; ++j)
            {
                if (oldLines[i - 1] == newLines[j - 1])
                    dp[i][j] = dp[i - 1][j - 1] + 1;
                else
                    dp[i][j] = std::max(dp[i - 1][j], dp[i][j - 1]);
            }
        }

        // 回溯生成 diff 行 (逆序, 之后 reverse)
        std::vector<SDiffLine> diffLines;
        r_int32 i = m, j = n;
        while (i > 0 || j > 0)
        {
            if (i > 0 && j > 0 && oldLines[i - 1] == newLines[j - 1])
            {
                SDiffLine line;
                line.eType = SDiffLine::Unchanged;
                line.qsText = oldLines[i - 1];
                line.nOldLine = i - 1;
                line.nNewLine = j - 1;
                diffLines.push_back(line);
                --i; --j;
            }
            else if (j > 0 && (i == 0 || dp[i][j - 1] >= dp[i - 1][j]))
            {
                SDiffLine line;
                line.eType = SDiffLine::Added;
                line.qsText = newLines[j - 1];
                line.nOldLine = -1;
                line.nNewLine = j - 1;
                diffLines.push_back(line);
                --j;
            }
            else
            {
                SDiffLine line;
                line.eType = SDiffLine::Removed;
                line.qsText = oldLines[i - 1];
                line.nOldLine = i - 1;
                line.nNewLine = -1;
                diffLines.push_back(line);
                --i;
            }
        }

        std::reverse(diffLines.begin(), diffLines.end());

        m_vLines = QVector<SDiffLine>(diffLines.begin(), diffLines.end());

        // 标记变更区域
        struct ChangeRegion { r_int32 start; r_int32 end; };
        std::vector<ChangeRegion> changes;
        r_int32 idx = 0;
        while (idx < static_cast<r_int32>(diffLines.size()))
        {
            if (diffLines[idx].eType != SDiffLine::Unchanged)
            {
                r_int32 start = idx;
                while (idx < static_cast<r_int32>(diffLines.size()) &&
                       diffLines[idx].eType != SDiffLine::Unchanged)
                    ++idx;
                changes.push_back({start, idx - 1});
            }
            else
            {
                ++idx;
            }
        }

        // 构建带上下文的 hunk, 合并相邻区域
        for (size_t c = 0; c < changes.size(); ++c)
        {
            r_int32 hunkStart = std::max(0, changes[c].start - DIFF_CONTEXT_LINES);
            r_int32 hunkEnd = std::min(static_cast<r_int32>(diffLines.size()) - 1,
                                   changes[c].end + DIFF_CONTEXT_LINES);

            while (c + 1 < changes.size() &&
                   hunkEnd >= changes[c + 1].start - DIFF_CONTEXT_LINES)
            {
                ++c;
                hunkEnd = std::min(static_cast<r_int32>(diffLines.size()) - 1,
                                   changes[c].end + DIFF_CONTEXT_LINES);
            }

            SDiffHunk hunk;
            hunk.nStartIndex = hunkStart;
            hunk.nEndIndex = hunkEnd;
            hunk.bAccepted = false;
            hunk.bRejected = false;
            m_vHunks.push_back(hunk);
        }
    }

    QVector<SDiffLine> CAiCodeDiff::hunkLines(r_int32 nIndex) const
    {
        if (nIndex < 0 || nIndex >= m_vHunks.size())
            return {};
        const SDiffHunk& hunk = m_vHunks[nIndex];
        return m_vLines.mid(hunk.nStartIndex, hunk.nEndIndex - hunk.nStartIndex + 1);
    }

    QString CAiCodeDiff::mergedCode() const
    {
        QStringList result;
        for (r_int32 i = 0; i < m_vLines.size(); ++i)
        {
            const SDiffLine& line = m_vLines[i];
            switch (line.eType)
            {
            case SDiffLine::Unchanged:
                result.append(line.qsText);
                break;
            case SDiffLine::Added:
                // Added 行仅在所属 hunk 被接受时才保留
                for (const SDiffHunk& hunk : m_vHunks)
                {
                    if (hunk.bAccepted &&
                        i >= hunk.nStartIndex && i <= hunk.nEndIndex)
                    {
                        result.append(line.qsText);
                        break;
                    }
                }
                break;
            case SDiffLine::Removed:
                // Removed 行在所属 hunk 被接受时移除, 否则保留
                {
                    bool bKeep = true;
                    for (const SDiffHunk& hunk : m_vHunks)
                    {
                        if (hunk.bAccepted &&
                            i >= hunk.nStartIndex && i <= hunk.nEndIndex)
                        {
                            bKeep = false;
                            break;
                        }
                    }
                    if (bKeep)
                        result.append(line.qsText);
                }
                break;
            }
        }
        return result.join('\n');
    }

    bool CAiCodeDiff::hasChanges() const
    {
        return !m_vHunks.isEmpty();
    }

    r_int32 CAiCodeDiff::pendingCount() const
    {
        r_int32 nCount = 0;
        for (const SDiffHunk& hunk : m_vHunks)
        {
            if (!hunk.bAccepted && !hunk.bRejected)
                ++nCount;
        }
        return nCount;
    }

    void CAiCodeDiff::acceptAll()
    {
        for (SDiffHunk& hunk : m_vHunks)
        {
            hunk.bAccepted = true;
            hunk.bRejected = false;
        }
    }

    void CAiCodeDiff::rejectAll()
    {
        for (SDiffHunk& hunk : m_vHunks)
        {
            hunk.bAccepted = false;
            hunk.bRejected = true;
        }
    }

    void CAiCodeDiff::acceptHunk(r_int32 nIndex)
    {
        if (nIndex >= 0 && nIndex < m_vHunks.size())
        {
            m_vHunks[nIndex].bAccepted = true;
            m_vHunks[nIndex].bRejected = false;
        }
    }

    void CAiCodeDiff::rejectHunk(r_int32 nIndex)
    {
        if (nIndex >= 0 && nIndex < m_vHunks.size())
        {
            m_vHunks[nIndex].bAccepted = false;
            m_vHunks[nIndex].bRejected = true;
        }
    }

    bool CAiCodeDiff::allDecided() const
    {
        for (const SDiffHunk& hunk : m_vHunks)
        {
            if (!hunk.bAccepted && !hunk.bRejected)
                return false;
        }
        return true;
    }
}
