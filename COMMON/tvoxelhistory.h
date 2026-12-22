#ifndef COMMON_TVOXELHISTORY_H_
#define COMMON_TVOXELHISTORY_H_
#pragma unmanaged

#include <vector>



//-----------------------------------------------------------------------------
// ボリュームの変更履歴（Undo / Redo 用）
// 1回の操作で値が変わったボクセルの番号を、フレーム番号と一緒に記録する
// 変わる前と後の値は、使う側が決めておく（例：Trim では 255 → 1）
// 3D では frame_idx を 0 に
//-----------------------------------------------------------------------------
class VoxelChangeHistory
{
public:
  class Record
  {
  public:
    int frame_idx;
    std::vector<int> voxel_ids;

    Record() {}
    Record(const int _frame_idx, const std::vector<int>& _voxel_ids)
    {
      frame_idx = _frame_idx;
      voxel_ids = _voxel_ids;
    }
  };

private:
  std::vector<Record> m_records;
  int m_num_applied; // 反映されている記録の数（Undo で減り、Redo で増える）

public:
  VoxelChangeHistory() { Clear(); }

  void Clear()
  {
    m_records.clear();
    m_num_applied = 0;
  }

  void Add(const int frame_idx, const std::vector<int>& voxel_ids)
  {
    m_records.resize(m_num_applied);
    m_records.push_back(Record(frame_idx, voxel_ids));
    ++m_num_applied;
  }

  // Undo / Redo -- 反映すべきRecordを返す（ないならnullptr）
  const Record* Undo()
  {
    if (m_num_applied <= 0) return nullptr;
    --m_num_applied;
    return &m_records[m_num_applied];
  }

  const Record* Redo()
  {
    if ((int)m_records.size() <= m_num_applied) return nullptr;
    ++m_num_applied;
    return &m_records[m_num_applied - 1];
  }
};



#endif
