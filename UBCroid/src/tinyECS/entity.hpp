#pragma once

class Entity {
    friend class SaveLoadSystem;

    unsigned int m_id;
    static unsigned int id_count;

public:
Entity()
{
	// ensure that each entity gets a unique ID
	m_id = id_count++; // assign and increment
}
    
	~Entity() { }
	operator unsigned int() { return m_id; }
    unsigned int id() { return m_id; }
};
