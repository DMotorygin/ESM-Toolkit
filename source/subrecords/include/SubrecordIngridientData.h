#pragma once
#include "SubrecordCommon.h"

// record ID
class ESMSubrecordIngridientData : public ESMSubrecordCommon // IRDT    
{
public:
	ESMSubrecordIngridientData(void) : m_Weight(0.0f), m_Value(0) {}
	ESMSubrecordIngridientData(std::shared_ptr<ESMSubrecordHeader>& subrecordHeader);
	virtual ~ESMSubrecordIngridientData(void) {}

	virtual bool Read(std::ifstream& input);
	virtual void Write(std::ostream& output);
	virtual const char* GetClassName(void) const { return "Ingrediant Data"; }
	virtual const char* GetShortName(void) const { return "IRDT"; }
	virtual size_t GetDataSize(void) const;

    const int* EffectID(void) const { return m_effectID.data(); }
    const int* AttrID(void) const { return m_attributeID.data(); }

protected:
	float m_Weight;
	int m_Value;

	// the size of following vectors is always 4
	std::vector<int> m_effectID;
	std::vector<int> m_skillID;
	std::vector<int> m_attributeID;
};

template <> inline const char* GetSubrecordShortName<ESMSubrecordIngridientData>(void) { return "IRDT"; }

