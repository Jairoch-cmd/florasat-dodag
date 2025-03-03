//
// Generated file, do not edit! Created by opp_msgtool 6.0 from routing/RoutingHeader.msg.
//

// Disable warnings about unused variables, empty switch stmts, etc:
#ifdef _MSC_VER
#  pragma warning(disable:4101)
#  pragma warning(disable:4065)
#endif

#if defined(__clang__)
#  pragma clang diagnostic ignored "-Wshadow"
#  pragma clang diagnostic ignored "-Wconversion"
#  pragma clang diagnostic ignored "-Wunused-parameter"
#  pragma clang diagnostic ignored "-Wc++98-compat"
#  pragma clang diagnostic ignored "-Wunreachable-code-break"
#  pragma clang diagnostic ignored "-Wold-style-cast"
#elif defined(__GNUC__)
#  pragma GCC diagnostic ignored "-Wshadow"
#  pragma GCC diagnostic ignored "-Wconversion"
#  pragma GCC diagnostic ignored "-Wunused-parameter"
#  pragma GCC diagnostic ignored "-Wold-style-cast"
#  pragma GCC diagnostic ignored "-Wsuggest-attribute=noreturn"
#  pragma GCC diagnostic ignored "-Wfloat-conversion"
#endif

#include <iostream>
#include <sstream>
#include <memory>
#include <type_traits>
#include "RoutingHeader_m.h"

namespace omnetpp {

// Template pack/unpack rules. They are declared *after* a1l type-specific pack functions for multiple reasons.
// They are in the omnetpp namespace, to allow them to be found by argument-dependent lookup via the cCommBuffer argument

// Packing/unpacking an std::vector
template<typename T, typename A>
void doParsimPacking(omnetpp::cCommBuffer *buffer, const std::vector<T,A>& v)
{
    int n = v.size();
    doParsimPacking(buffer, n);
    for (int i = 0; i < n; i++)
        doParsimPacking(buffer, v[i]);
}

template<typename T, typename A>
void doParsimUnpacking(omnetpp::cCommBuffer *buffer, std::vector<T,A>& v)
{
    int n;
    doParsimUnpacking(buffer, n);
    v.resize(n);
    for (int i = 0; i < n; i++)
        doParsimUnpacking(buffer, v[i]);
}

// Packing/unpacking an std::list
template<typename T, typename A>
void doParsimPacking(omnetpp::cCommBuffer *buffer, const std::list<T,A>& l)
{
    doParsimPacking(buffer, (int)l.size());
    for (typename std::list<T,A>::const_iterator it = l.begin(); it != l.end(); ++it)
        doParsimPacking(buffer, (T&)*it);
}

template<typename T, typename A>
void doParsimUnpacking(omnetpp::cCommBuffer *buffer, std::list<T,A>& l)
{
    int n;
    doParsimUnpacking(buffer, n);
    for (int i = 0; i < n; i++) {
        l.push_back(T());
        doParsimUnpacking(buffer, l.back());
    }
}

// Packing/unpacking an std::set
template<typename T, typename Tr, typename A>
void doParsimPacking(omnetpp::cCommBuffer *buffer, const std::set<T,Tr,A>& s)
{
    doParsimPacking(buffer, (int)s.size());
    for (typename std::set<T,Tr,A>::const_iterator it = s.begin(); it != s.end(); ++it)
        doParsimPacking(buffer, *it);
}

template<typename T, typename Tr, typename A>
void doParsimUnpacking(omnetpp::cCommBuffer *buffer, std::set<T,Tr,A>& s)
{
    int n;
    doParsimUnpacking(buffer, n);
    for (int i = 0; i < n; i++) {
        T x;
        doParsimUnpacking(buffer, x);
        s.insert(x);
    }
}

// Packing/unpacking an std::map
template<typename K, typename V, typename Tr, typename A>
void doParsimPacking(omnetpp::cCommBuffer *buffer, const std::map<K,V,Tr,A>& m)
{
    doParsimPacking(buffer, (int)m.size());
    for (typename std::map<K,V,Tr,A>::const_iterator it = m.begin(); it != m.end(); ++it) {
        doParsimPacking(buffer, it->first);
        doParsimPacking(buffer, it->second);
    }
}

template<typename K, typename V, typename Tr, typename A>
void doParsimUnpacking(omnetpp::cCommBuffer *buffer, std::map<K,V,Tr,A>& m)
{
    int n;
    doParsimUnpacking(buffer, n);
    for (int i = 0; i < n; i++) {
        K k; V v;
        doParsimUnpacking(buffer, k);
        doParsimUnpacking(buffer, v);
        m[k] = v;
    }
}

// Default pack/unpack function for arrays
template<typename T>
void doParsimArrayPacking(omnetpp::cCommBuffer *b, const T *t, int n)
{
    for (int i = 0; i < n; i++)
        doParsimPacking(b, t[i]);
}

template<typename T>
void doParsimArrayUnpacking(omnetpp::cCommBuffer *b, T *t, int n)
{
    for (int i = 0; i < n; i++)
        doParsimUnpacking(b, t[i]);
}

// Default rule to prevent compiler from choosing base class' doParsimPacking() function
template<typename T>
void doParsimPacking(omnetpp::cCommBuffer *, const T& t)
{
    throw omnetpp::cRuntimeError("Parsim error: No doParsimPacking() function for type %s", omnetpp::opp_typename(typeid(t)));
}

template<typename T>
void doParsimUnpacking(omnetpp::cCommBuffer *, T& t)
{
    throw omnetpp::cRuntimeError("Parsim error: No doParsimUnpacking() function for type %s", omnetpp::opp_typename(typeid(t)));
}

}  // namespace omnetpp

namespace flora {

Register_Enum(flora::ToS, (flora::ToS::LOW, flora::ToS::NORMAL, flora::ToS::HIGH));

Register_Enum(flora::Type, (flora::Type::G2G, flora::Type::S2S, flora::Type::SBroadcast));

Register_Class(RoutingHeader)

RoutingHeader::RoutingHeader() : ::inet::FieldsChunk()
{
}

RoutingHeader::RoutingHeader(const RoutingHeader& other) : ::inet::FieldsChunk(other)
{
    copy(other);
}

RoutingHeader::~RoutingHeader()
{
}

RoutingHeader& RoutingHeader::operator=(const RoutingHeader& other)
{
    if (this == &other) return *this;
    ::inet::FieldsChunk::operator=(other);
    copy(other);
    return *this;
}

void RoutingHeader::copy(const RoutingHeader& other)
{
    this->tos = other.tos;
    this->type = other.type;
    this->totalLength = other.totalLength;
    this->ident = other.ident;
    this->TTL = other.TTL;
    this->srcSat = other.srcSat;
    this->dstSat = other.dstSat;
    this->srcGs = other.srcGs;
    this->dstGs = other.dstGs;
}

void RoutingHeader::parsimPack(omnetpp::cCommBuffer *b) const
{
    ::inet::FieldsChunk::parsimPack(b);
    doParsimPacking(b,this->tos);
    doParsimPacking(b,this->type);
    doParsimPacking(b,this->totalLength);
    doParsimPacking(b,this->ident);
    doParsimPacking(b,this->TTL);
    doParsimPacking(b,this->srcSat);
    doParsimPacking(b,this->dstSat);
    doParsimPacking(b,this->srcGs);
    doParsimPacking(b,this->dstGs);
}

void RoutingHeader::parsimUnpack(omnetpp::cCommBuffer *b)
{
    ::inet::FieldsChunk::parsimUnpack(b);
    doParsimUnpacking(b,this->tos);
    doParsimUnpacking(b,this->type);
    doParsimUnpacking(b,this->totalLength);
    doParsimUnpacking(b,this->ident);
    doParsimUnpacking(b,this->TTL);
    doParsimUnpacking(b,this->srcSat);
    doParsimUnpacking(b,this->dstSat);
    doParsimUnpacking(b,this->srcGs);
    doParsimUnpacking(b,this->dstGs);
}

ToS RoutingHeader::getTos() const
{
    return this->tos;
}

void RoutingHeader::setTos(ToS tos)
{
    handleChange();
    this->tos = tos;
}

Type RoutingHeader::getType() const
{
    return this->type;
}

void RoutingHeader::setType(Type type)
{
    handleChange();
    this->type = type;
}

::inet::B RoutingHeader::getTotalLength() const
{
    return this->totalLength;
}

void RoutingHeader::setTotalLength(::inet::B totalLength)
{
    handleChange();
    this->totalLength = totalLength;
}

int RoutingHeader::getIdent() const
{
    return this->ident;
}

void RoutingHeader::setIdent(int ident)
{
    handleChange();
    this->ident = ident;
}

int RoutingHeader::getTTL() const
{
    return this->TTL;
}

void RoutingHeader::setTTL(int TTL)
{
    handleChange();
    this->TTL = TTL;
}

int RoutingHeader::getSrcSat() const
{
    return this->srcSat;
}

void RoutingHeader::setSrcSat(int srcSat)
{
    handleChange();
    this->srcSat = srcSat;
}

int RoutingHeader::getDstSat() const
{
    return this->dstSat;
}

void RoutingHeader::setDstSat(int dstSat)
{
    handleChange();
    this->dstSat = dstSat;
}

int RoutingHeader::getSrcGs() const
{
    return this->srcGs;
}

void RoutingHeader::setSrcGs(int srcGs)
{
    handleChange();
    this->srcGs = srcGs;
}

int RoutingHeader::getDstGs() const
{
    return this->dstGs;
}

void RoutingHeader::setDstGs(int dstGs)
{
    handleChange();
    this->dstGs = dstGs;
}

class RoutingHeaderDescriptor : public omnetpp::cClassDescriptor
{
  private:
    mutable const char **propertyNames;
    enum FieldConstants {
        FIELD_tos,
        FIELD_type,
        FIELD_totalLength,
        FIELD_ident,
        FIELD_TTL,
        FIELD_srcSat,
        FIELD_dstSat,
        FIELD_srcGs,
        FIELD_dstGs,
    };
  public:
    RoutingHeaderDescriptor();
    virtual ~RoutingHeaderDescriptor();

    virtual bool doesSupport(omnetpp::cObject *obj) const override;
    virtual const char **getPropertyNames() const override;
    virtual const char *getProperty(const char *propertyName) const override;
    virtual int getFieldCount() const override;
    virtual const char *getFieldName(int field) const override;
    virtual int findField(const char *fieldName) const override;
    virtual unsigned int getFieldTypeFlags(int field) const override;
    virtual const char *getFieldTypeString(int field) const override;
    virtual const char **getFieldPropertyNames(int field) const override;
    virtual const char *getFieldProperty(int field, const char *propertyName) const override;
    virtual int getFieldArraySize(omnetpp::any_ptr object, int field) const override;
    virtual void setFieldArraySize(omnetpp::any_ptr object, int field, int size) const override;

    virtual const char *getFieldDynamicTypeString(omnetpp::any_ptr object, int field, int i) const override;
    virtual std::string getFieldValueAsString(omnetpp::any_ptr object, int field, int i) const override;
    virtual void setFieldValueAsString(omnetpp::any_ptr object, int field, int i, const char *value) const override;
    virtual omnetpp::cValue getFieldValue(omnetpp::any_ptr object, int field, int i) const override;
    virtual void setFieldValue(omnetpp::any_ptr object, int field, int i, const omnetpp::cValue& value) const override;

    virtual const char *getFieldStructName(int field) const override;
    virtual omnetpp::any_ptr getFieldStructValuePointer(omnetpp::any_ptr object, int field, int i) const override;
    virtual void setFieldStructValuePointer(omnetpp::any_ptr object, int field, int i, omnetpp::any_ptr ptr) const override;
};

Register_ClassDescriptor(RoutingHeaderDescriptor)

RoutingHeaderDescriptor::RoutingHeaderDescriptor() : omnetpp::cClassDescriptor(omnetpp::opp_typename(typeid(flora::RoutingHeader)), "inet::FieldsChunk")
{
    propertyNames = nullptr;
}

RoutingHeaderDescriptor::~RoutingHeaderDescriptor()
{
    delete[] propertyNames;
}

bool RoutingHeaderDescriptor::doesSupport(omnetpp::cObject *obj) const
{
    return dynamic_cast<RoutingHeader *>(obj)!=nullptr;
}

const char **RoutingHeaderDescriptor::getPropertyNames() const
{
    if (!propertyNames) {
        static const char *names[] = {  nullptr };
        omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
        const char **baseNames = base ? base->getPropertyNames() : nullptr;
        propertyNames = mergeLists(baseNames, names);
    }
    return propertyNames;
}

const char *RoutingHeaderDescriptor::getProperty(const char *propertyName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    return base ? base->getProperty(propertyName) : nullptr;
}

int RoutingHeaderDescriptor::getFieldCount() const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    return base ? 9+base->getFieldCount() : 9;
}

unsigned int RoutingHeaderDescriptor::getFieldTypeFlags(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldTypeFlags(field);
        field -= base->getFieldCount();
    }
    static unsigned int fieldTypeFlags[] = {
        FD_ISEDITABLE,    // FIELD_tos
        FD_ISEDITABLE,    // FIELD_type
        FD_ISEDITABLE,    // FIELD_totalLength
        FD_ISEDITABLE,    // FIELD_ident
        FD_ISEDITABLE,    // FIELD_TTL
        FD_ISEDITABLE,    // FIELD_srcSat
        FD_ISEDITABLE,    // FIELD_dstSat
        FD_ISEDITABLE,    // FIELD_srcGs
        FD_ISEDITABLE,    // FIELD_dstGs
    };
    return (field >= 0 && field < 9) ? fieldTypeFlags[field] : 0;
}

const char *RoutingHeaderDescriptor::getFieldName(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldName(field);
        field -= base->getFieldCount();
    }
    static const char *fieldNames[] = {
        "tos",
        "type",
        "totalLength",
        "ident",
        "TTL",
        "srcSat",
        "dstSat",
        "srcGs",
        "dstGs",
    };
    return (field >= 0 && field < 9) ? fieldNames[field] : nullptr;
}

int RoutingHeaderDescriptor::findField(const char *fieldName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    int baseIndex = base ? base->getFieldCount() : 0;
    if (strcmp(fieldName, "tos") == 0) return baseIndex + 0;
    if (strcmp(fieldName, "type") == 0) return baseIndex + 1;
    if (strcmp(fieldName, "totalLength") == 0) return baseIndex + 2;
    if (strcmp(fieldName, "ident") == 0) return baseIndex + 3;
    if (strcmp(fieldName, "TTL") == 0) return baseIndex + 4;
    if (strcmp(fieldName, "srcSat") == 0) return baseIndex + 5;
    if (strcmp(fieldName, "dstSat") == 0) return baseIndex + 6;
    if (strcmp(fieldName, "srcGs") == 0) return baseIndex + 7;
    if (strcmp(fieldName, "dstGs") == 0) return baseIndex + 8;
    return base ? base->findField(fieldName) : -1;
}

const char *RoutingHeaderDescriptor::getFieldTypeString(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldTypeString(field);
        field -= base->getFieldCount();
    }
    static const char *fieldTypeStrings[] = {
        "flora::ToS",    // FIELD_tos
        "flora::Type",    // FIELD_type
        "inet::B",    // FIELD_totalLength
        "int",    // FIELD_ident
        "int",    // FIELD_TTL
        "int",    // FIELD_srcSat
        "int",    // FIELD_dstSat
        "int",    // FIELD_srcGs
        "int",    // FIELD_dstGs
    };
    return (field >= 0 && field < 9) ? fieldTypeStrings[field] : nullptr;
}

const char **RoutingHeaderDescriptor::getFieldPropertyNames(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldPropertyNames(field);
        field -= base->getFieldCount();
    }
    switch (field) {
        case FIELD_tos: {
            static const char *names[] = { "enum",  nullptr };
            return names;
        }
        case FIELD_type: {
            static const char *names[] = { "enum",  nullptr };
            return names;
        }
        default: return nullptr;
    }
}

const char *RoutingHeaderDescriptor::getFieldProperty(int field, const char *propertyName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldProperty(field, propertyName);
        field -= base->getFieldCount();
    }
    switch (field) {
        case FIELD_tos:
            if (!strcmp(propertyName, "enum")) return "flora::ToS";
            return nullptr;
        case FIELD_type:
            if (!strcmp(propertyName, "enum")) return "flora::Type";
            return nullptr;
        default: return nullptr;
    }
}

int RoutingHeaderDescriptor::getFieldArraySize(omnetpp::any_ptr object, int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldArraySize(object, field);
        field -= base->getFieldCount();
    }
    RoutingHeader *pp = omnetpp::fromAnyPtr<RoutingHeader>(object); (void)pp;
    switch (field) {
        default: return 0;
    }
}

void RoutingHeaderDescriptor::setFieldArraySize(omnetpp::any_ptr object, int field, int size) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldArraySize(object, field, size);
            return;
        }
        field -= base->getFieldCount();
    }
    RoutingHeader *pp = omnetpp::fromAnyPtr<RoutingHeader>(object); (void)pp;
    switch (field) {
        default: throw omnetpp::cRuntimeError("Cannot set array size of field %d of class 'RoutingHeader'", field);
    }
}

const char *RoutingHeaderDescriptor::getFieldDynamicTypeString(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldDynamicTypeString(object,field,i);
        field -= base->getFieldCount();
    }
    RoutingHeader *pp = omnetpp::fromAnyPtr<RoutingHeader>(object); (void)pp;
    switch (field) {
        default: return nullptr;
    }
}

std::string RoutingHeaderDescriptor::getFieldValueAsString(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldValueAsString(object,field,i);
        field -= base->getFieldCount();
    }
    RoutingHeader *pp = omnetpp::fromAnyPtr<RoutingHeader>(object); (void)pp;
    switch (field) {
        case FIELD_tos: return enum2string(pp->getTos(), "flora::ToS");
        case FIELD_type: return enum2string(pp->getType(), "flora::Type");
        case FIELD_totalLength: return unit2string(pp->getTotalLength());
        case FIELD_ident: return long2string(pp->getIdent());
        case FIELD_TTL: return long2string(pp->getTTL());
        case FIELD_srcSat: return long2string(pp->getSrcSat());
        case FIELD_dstSat: return long2string(pp->getDstSat());
        case FIELD_srcGs: return long2string(pp->getSrcGs());
        case FIELD_dstGs: return long2string(pp->getDstGs());
        default: return "";
    }
}

void RoutingHeaderDescriptor::setFieldValueAsString(omnetpp::any_ptr object, int field, int i, const char *value) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldValueAsString(object, field, i, value);
            return;
        }
        field -= base->getFieldCount();
    }
    RoutingHeader *pp = omnetpp::fromAnyPtr<RoutingHeader>(object); (void)pp;
    switch (field) {
        case FIELD_tos: pp->setTos((flora::ToS)string2enum(value, "flora::ToS")); break;
        case FIELD_type: pp->setType((flora::Type)string2enum(value, "flora::Type")); break;
        case FIELD_totalLength: pp->setTotalLength(B(string2long(value))); break;
        case FIELD_ident: pp->setIdent(string2long(value)); break;
        case FIELD_TTL: pp->setTTL(string2long(value)); break;
        case FIELD_srcSat: pp->setSrcSat(string2long(value)); break;
        case FIELD_dstSat: pp->setDstSat(string2long(value)); break;
        case FIELD_srcGs: pp->setSrcGs(string2long(value)); break;
        case FIELD_dstGs: pp->setDstGs(string2long(value)); break;
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'RoutingHeader'", field);
    }
}

omnetpp::cValue RoutingHeaderDescriptor::getFieldValue(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldValue(object,field,i);
        field -= base->getFieldCount();
    }
    RoutingHeader *pp = omnetpp::fromAnyPtr<RoutingHeader>(object); (void)pp;
    switch (field) {
        case FIELD_tos: return static_cast<int>(pp->getTos());
        case FIELD_type: return static_cast<int>(pp->getType());
        case FIELD_totalLength: return cValue(pp->getTotalLength().get(),"B");
        case FIELD_ident: return pp->getIdent();
        case FIELD_TTL: return pp->getTTL();
        case FIELD_srcSat: return pp->getSrcSat();
        case FIELD_dstSat: return pp->getDstSat();
        case FIELD_srcGs: return pp->getSrcGs();
        case FIELD_dstGs: return pp->getDstGs();
        default: throw omnetpp::cRuntimeError("Cannot return field %d of class 'RoutingHeader' as cValue -- field index out of range?", field);
    }
}

void RoutingHeaderDescriptor::setFieldValue(omnetpp::any_ptr object, int field, int i, const omnetpp::cValue& value) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldValue(object, field, i, value);
            return;
        }
        field -= base->getFieldCount();
    }
    RoutingHeader *pp = omnetpp::fromAnyPtr<RoutingHeader>(object); (void)pp;
    switch (field) {
        case FIELD_tos: pp->setTos(static_cast<flora::ToS>(value.intValue())); break;
        case FIELD_type: pp->setType(static_cast<flora::Type>(value.intValue())); break;
        case FIELD_totalLength: pp->setTotalLength(B(value.intValueInUnit("B"))); break;
        case FIELD_ident: pp->setIdent(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_TTL: pp->setTTL(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_srcSat: pp->setSrcSat(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_dstSat: pp->setDstSat(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_srcGs: pp->setSrcGs(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_dstGs: pp->setDstGs(omnetpp::checked_int_cast<int>(value.intValue())); break;
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'RoutingHeader'", field);
    }
}

const char *RoutingHeaderDescriptor::getFieldStructName(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldStructName(field);
        field -= base->getFieldCount();
    }
    switch (field) {
        default: return nullptr;
    };
}

omnetpp::any_ptr RoutingHeaderDescriptor::getFieldStructValuePointer(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldStructValuePointer(object, field, i);
        field -= base->getFieldCount();
    }
    RoutingHeader *pp = omnetpp::fromAnyPtr<RoutingHeader>(object); (void)pp;
    switch (field) {
        default: return omnetpp::any_ptr(nullptr);
    }
}

void RoutingHeaderDescriptor::setFieldStructValuePointer(omnetpp::any_ptr object, int field, int i, omnetpp::any_ptr ptr) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldStructValuePointer(object, field, i, ptr);
            return;
        }
        field -= base->getFieldCount();
    }
    RoutingHeader *pp = omnetpp::fromAnyPtr<RoutingHeader>(object); (void)pp;
    switch (field) {
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'RoutingHeader'", field);
    }
}

}  // namespace flora

namespace omnetpp {

}  // namespace omnetpp

