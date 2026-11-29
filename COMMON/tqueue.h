#ifndef COMMON_TQUEUE_H_
#define COMMON_TQUEUE_H_
#pragma unmanaged


// TQueue : リングバッファによる両端キュー
// Simple and fast since this class perform no error check （空のキューへの front/pop などは呼び出し側で防ぐ）
// "head" indicates the head element
// "tail" indicates the next of the last element (常に一つは空白がある)
// 
// MSVCのstd::dequeはブロックが小さく、大量の要素を扱うと遅いため自作


#include <iostream>
#include <algorithm>

#define T_QUEUE_INIT_SIZE 40

template<class T>
class TQueue
{
  int m_size, m_tail, m_head;
  T  *m_data;
public:
  ~TQueue() { delete[] m_data; }


  //init_size : キューが最初に用意しておくメモリサイズ (要素数)
  //上限に達したときは現在のサイズの2倍を再確保する
  TQueue(const int init_size = T_QUEUE_INIT_SIZE)
  {
    m_size = std::max(10, init_size);
    m_data = new T[m_size];
    m_tail = m_head = 0;
  }


  TQueue(const TQueue &src) 
  {
    Set(src);
  }


  TQueue& operator=(const TQueue& src) 
  {
    if (this == &src) return *this;
    delete[] m_data; 
    Set(src);
    return *this;
  }

  inline void swap(TQueue &trgt) 
  {
    int t; 
    T* p;
    t = m_size; m_size = trgt.m_size; trgt.m_size = t;
    t = m_tail; m_tail = trgt.m_tail; trgt.m_tail = t;
    t = m_head; m_head = trgt.m_head; trgt.m_head = t;
    p = m_data; m_data = trgt.m_data; trgt.m_data = p;
  }

  inline bool empty() { return m_tail == m_head; }
  inline void clear() { m_tail = m_head = 0; }
  inline T&   front() { return m_data[m_head]; }
  inline T&   back()  { return m_data[(m_tail == 0) ? m_size - 1 : m_tail - 1]; }
  inline void pop_front() { m_head++; if (m_head == m_size) m_head = 0;    }
  inline void pop_back()  { m_tail--; if (m_tail < 0) m_tail = m_size - 1; }

  inline int  size()const { //要素数を返す 
    return (m_tail >= m_head) ? m_tail - m_head : m_tail + m_size - m_head;
  }

  inline void push_back(const T &n)
  {
    m_data[m_tail] = n;
    m_tail++;
    if (m_tail == m_size) m_tail = 0;
    if (m_tail == m_head) increase_size();//サイズ拡張
  }

  inline void push_front(const T &n)
  {
    --m_head;
    if (m_head < 0) m_head = m_size - 1;
    m_data[m_head] = n;
    if (m_tail == m_head) increase_size();//サイズ拡張
  }

  //i番目の要素を返す
  inline   T& operator[](const int& i)
  {
    int idx = i + m_head;
    if (idx >= m_size) idx -= m_size;
    return m_data[idx];
  }

  inline   T  operator[](const int& i) const
  {
    int idx = i + m_head;
    if (idx >= m_size) idx -= m_size;
    return m_data[idx];
  }



private:
  //src の中身をセット（m_data は新しく確保する）
  //memcpy は浅いコピーになるので使わない
  inline void Set(const TQueue &src)
  {
    m_size = src.m_size;
    m_tail = src.m_tail;
    m_head = src.m_head;
    m_data = new T[m_size];
    if (m_head < m_tail)
    {
      for (int i = m_head; i < m_tail; ++i)
        m_data[i] = src.m_data[i];
    }
    else
    {
      for (int i = m_head; i < m_size; ++i)
        m_data[i] = src.m_data[i];
      for (int i = 0; i < m_tail; ++i)
        m_data[i] = src.m_data[i];
    }
  }

  inline void increase_size()
  {
    T* newData = new T[2 * m_size];

    //head -- m_size-1 をコピー (memcpyは浅いコピーだから使っちゃダメ)
    int newI = 0;
    for (int i = m_head; i < m_size; ++i, ++newI) newData[newI] = m_data[i];
    for (int i = 0; i < m_tail; ++i, ++newI) newData[newI] = m_data[i];

    delete[] m_data;
    m_data = newData;

    m_head = 0;
    m_tail = m_size;
    m_size = 2 * m_size;
  }

public:
  //debug用
  void vis()
  {
    std::cout << "\n";
    std::cout << m_size << " " << m_head << " " << m_tail << "\n";
    for (int i = 0; i < m_size; ++i) {
      if (i == m_head) std::cout << "h";
      if (i == m_tail) std::cout << "t";
      std::cout << m_data[i] << " ";
    }
    std::cout << "\n";
  }

};

#endif