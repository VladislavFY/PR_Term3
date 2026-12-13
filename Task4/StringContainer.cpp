#include "StringContainer.h"

StringContainer::Block::Block(int block_size)
    : data(new char[block_size]), size(block_size), used(0), next(nullptr)
{
}

StringContainer::StringContainer(int block_size)
    : m_first(nullptr), m_last(nullptr), m_block_size(block_size), m_count(0)
{
    if (m_block_size <= 0) m_block_size = 64;
}

StringContainer::~StringContainer()
{
    clear();
}

char* StringContainer::add(const char *str)
{
    if (str == nullptr) return nullptr;

    std::size_t len = std::strlen(str);
    if (len >= 1000000000) return nullptr;

    int length = (int)(len + 1);

    if (m_last == nullptr || m_last->size - m_last->used < length)
    {
        int size = m_block_size;
        if (length > (size)) size = length;

        std::unique_ptr<Block> block(new Block(size));
        Block *place = block.get();

        if (m_last == nullptr)
            m_first = std::move(block);
        else
            m_last->next = std::move(block);

        m_last = place;
    }

    char *place = m_last->data.get() + m_last->used;
    std::memcpy(place, str, length);
    m_last->used += (int)length;
    m_count++;

    return place;
}

void StringContainer::clear()
{
    while (m_first != nullptr)
    {
        std::unique_ptr<Block> next =
            std::move(m_first->next);

        m_first = std::move(next);
    }

    m_last = nullptr;
    m_count = 0;
}

int StringContainer::count() const
{
    return m_count;
}

//Iterator things:

StringContainer::Iterator::Iterator(const Block *block){
    m_block = block;
    m_pos = 0;
}

const char* StringContainer::Iterator::operator*() const{
    return m_block->data.get() + m_pos;
}

StringContainer::Iterator& StringContainer::Iterator::operator++(){
    m_pos += std::strlen(m_block->data.get() + m_pos) + 1;
    
    if(m_pos >= m_block->used){
        m_block = m_block->next.get();
        m_pos = 0;
    }
    
    return *this;
}

bool StringContainer::Iterator::operator!=(const Iterator &b) const{
    return m_block != b.m_block || m_pos != b.m_pos;
}

StringContainer::Iterator StringContainer::begin() const{
    return Iterator(m_first.get());
}

StringContainer::Iterator StringContainer::end() const{
    return Iterator(nullptr);
}




