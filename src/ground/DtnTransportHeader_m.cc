//
// Generated file, do not edit! Created by opp_msgtool 6.0 from ground/DtnTransportHeader.msg.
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
#include "DtnTransportHeader_m.h"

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

namespace inet {

Register_Class(DtnTransportHeader)

DtnTransportHeader::DtnTransportHeader() : ::inet::FieldsChunk()
{
}

DtnTransportHeader::DtnTransportHeader(const DtnTransportHeader& other) : ::inet::FieldsChunk(other)
{
    copy(other);
}

DtnTransportHeader::~DtnTransportHeader()
{
}

DtnTransportHeader& DtnTransportHeader::operator=(const DtnTransportHeader& other)
{
    if (this == &other) return *this;
    ::inet::FieldsChunk::operator=(other);
    copy(other);
    return *this;
}

void DtnTransportHeader::copy(const DtnTransportHeader& other)
{
    this->bundlesNumber = other.bundlesNumber;
    this->destinationEid = other.destinationEid;
    this->size = other.size;
    this->ttl = other.ttl;
    this->interval = other.interval;
}

void DtnTransportHeader::parsimPack(omnetpp::cCommBuffer *b) const
{
    ::inet::FieldsChunk::parsimPack(b);
    doParsimPacking(b,this->bundlesNumber);
    doParsimPacking(b,this->destinationEid);
    doParsimPacking(b,this->size);
    doParsimPacking(b,this->ttl);
    doParsimPacking(b,this->interval);
}

void DtnTransportHeader::parsimUnpack(omnetpp::cCommBuffer *b)
{
    ::inet::FieldsChunk::parsimUnpack(b);
    doParsimUnpacking(b,this->bundlesNumber);
    doParsimUnpacking(b,this->destinationEid);
    doParsimUnpacking(b,this->size);
    doParsimUnpacking(b,this->ttl);
    doParsimUnpacking(b,this->interval);
}

int DtnTransportHeader::getBundlesNumber() const
{
    return this->bundlesNumber;
}

void DtnTransportHeader::setBundlesNumber(int bundlesNumber)
{
    handleChange();
    this->bundlesNumber = bundlesNumber;
}

int DtnTransportHeader::getDestinationEid() const
{
    return this->destinationEid;
}

void DtnTransportHeader::setDestinationEid(int destinationEid)
{
    handleChange();
    this->destinationEid = destinationEid;
}

int DtnTransportHeader::getSize() const
{
    return this->size;
}

void DtnTransportHeader::setSize(int size)
{
    handleChange();
    this->size = size;
}

double DtnTransportHeader::getTtl() const
{
    return this->ttl;
}

void DtnTransportHeader::setTtl(double ttl)
{
    handleChange();
    this->ttl = ttl;
}

double DtnTransportHeader::getInterval() const
{
    return this->interval;
}

void DtnTransportHeader::setInterval(double interval)
{
    handleChange();
    this->interval = interval;
}

class DtnTransportHeaderDescriptor : public omnetpp::cClassDescriptor
{
  private:
    mutable const char **propertyNames;
    enum FieldConstants {
        FIELD_bundlesNumber,
        FIELD_destinationEid,
        FIELD_size,
        FIELD_ttl,
        FIELD_interval,
    };
  public:
    DtnTransportHeaderDescriptor();
    virtual ~DtnTransportHeaderDescriptor();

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

Register_ClassDescriptor(DtnTransportHeaderDescriptor)

DtnTransportHeaderDescriptor::DtnTransportHeaderDescriptor() : omnetpp::cClassDescriptor(omnetpp::opp_typename(typeid(inet::DtnTransportHeader)), "inet::FieldsChunk")
{
    propertyNames = nullptr;
}

DtnTransportHeaderDescriptor::~DtnTransportHeaderDescriptor()
{
    delete[] propertyNames;
}

bool DtnTransportHeaderDescriptor::doesSupport(omnetpp::cObject *obj) const
{
    return dynamic_cast<DtnTransportHeader *>(obj)!=nullptr;
}

const char **DtnTransportHeaderDescriptor::getPropertyNames() const
{
    if (!propertyNames) {
        static const char *names[] = {  nullptr };
        omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
        const char **baseNames = base ? base->getPropertyNames() : nullptr;
        propertyNames = mergeLists(baseNames, names);
    }
    return propertyNames;
}

const char *DtnTransportHeaderDescriptor::getProperty(const char *propertyName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    return base ? base->getProperty(propertyName) : nullptr;
}

int DtnTransportHeaderDescriptor::getFieldCount() const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    return base ? 5+base->getFieldCount() : 5;
}

unsigned int DtnTransportHeaderDescriptor::getFieldTypeFlags(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldTypeFlags(field);
        field -= base->getFieldCount();
    }
    static unsigned int fieldTypeFlags[] = {
        FD_ISEDITABLE,    // FIELD_bundlesNumber
        FD_ISEDITABLE,    // FIELD_destinationEid
        FD_ISEDITABLE,    // FIELD_size
        FD_ISEDITABLE,    // FIELD_ttl
        FD_ISEDITABLE,    // FIELD_interval
    };
    return (field >= 0 && field < 5) ? fieldTypeFlags[field] : 0;
}

const char *DtnTransportHeaderDescriptor::getFieldName(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldName(field);
        field -= base->getFieldCount();
    }
    static const char *fieldNames[] = {
        "bundlesNumber",
        "destinationEid",
        "size",
        "ttl",
        "interval",
    };
    return (field >= 0 && field < 5) ? fieldNames[field] : nullptr;
}

int DtnTransportHeaderDescriptor::findField(const char *fieldName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    int baseIndex = base ? base->getFieldCount() : 0;
    if (strcmp(fieldName, "bundlesNumber") == 0) return baseIndex + 0;
    if (strcmp(fieldName, "destinationEid") == 0) return baseIndex + 1;
    if (strcmp(fieldName, "size") == 0) return baseIndex + 2;
    if (strcmp(fieldName, "ttl") == 0) return baseIndex + 3;
    if (strcmp(fieldName, "interval") == 0) return baseIndex + 4;
    return base ? base->findField(fieldName) : -1;
}

const char *DtnTransportHeaderDescriptor::getFieldTypeString(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldTypeString(field);
        field -= base->getFieldCount();
    }
    static const char *fieldTypeStrings[] = {
        "int",    // FIELD_bundlesNumber
        "int",    // FIELD_destinationEid
        "int",    // FIELD_size
        "double",    // FIELD_ttl
        "double",    // FIELD_interval
    };
    return (field >= 0 && field < 5) ? fieldTypeStrings[field] : nullptr;
}

const char **DtnTransportHeaderDescriptor::getFieldPropertyNames(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldPropertyNames(field);
        field -= base->getFieldCount();
    }
    switch (field) {
        default: return nullptr;
    }
}

const char *DtnTransportHeaderDescriptor::getFieldProperty(int field, const char *propertyName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldProperty(field, propertyName);
        field -= base->getFieldCount();
    }
    switch (field) {
        default: return nullptr;
    }
}

int DtnTransportHeaderDescriptor::getFieldArraySize(omnetpp::any_ptr object, int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldArraySize(object, field);
        field -= base->getFieldCount();
    }
    DtnTransportHeader *pp = omnetpp::fromAnyPtr<DtnTransportHeader>(object); (void)pp;
    switch (field) {
        default: return 0;
    }
}

void DtnTransportHeaderDescriptor::setFieldArraySize(omnetpp::any_ptr object, int field, int size) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldArraySize(object, field, size);
            return;
        }
        field -= base->getFieldCount();
    }
    DtnTransportHeader *pp = omnetpp::fromAnyPtr<DtnTransportHeader>(object); (void)pp;
    switch (field) {
        default: throw omnetpp::cRuntimeError("Cannot set array size of field %d of class 'DtnTransportHeader'", field);
    }
}

const char *DtnTransportHeaderDescriptor::getFieldDynamicTypeString(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldDynamicTypeString(object,field,i);
        field -= base->getFieldCount();
    }
    DtnTransportHeader *pp = omnetpp::fromAnyPtr<DtnTransportHeader>(object); (void)pp;
    switch (field) {
        default: return nullptr;
    }
}

std::string DtnTransportHeaderDescriptor::getFieldValueAsString(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldValueAsString(object,field,i);
        field -= base->getFieldCount();
    }
    DtnTransportHeader *pp = omnetpp::fromAnyPtr<DtnTransportHeader>(object); (void)pp;
    switch (field) {
        case FIELD_bundlesNumber: return long2string(pp->getBundlesNumber());
        case FIELD_destinationEid: return long2string(pp->getDestinationEid());
        case FIELD_size: return long2string(pp->getSize());
        case FIELD_ttl: return double2string(pp->getTtl());
        case FIELD_interval: return double2string(pp->getInterval());
        default: return "";
    }
}

void DtnTransportHeaderDescriptor::setFieldValueAsString(omnetpp::any_ptr object, int field, int i, const char *value) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldValueAsString(object, field, i, value);
            return;
        }
        field -= base->getFieldCount();
    }
    DtnTransportHeader *pp = omnetpp::fromAnyPtr<DtnTransportHeader>(object); (void)pp;
    switch (field) {
        case FIELD_bundlesNumber: pp->setBundlesNumber(string2long(value)); break;
        case FIELD_destinationEid: pp->setDestinationEid(string2long(value)); break;
        case FIELD_size: pp->setSize(string2long(value)); break;
        case FIELD_ttl: pp->setTtl(string2double(value)); break;
        case FIELD_interval: pp->setInterval(string2double(value)); break;
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'DtnTransportHeader'", field);
    }
}

omnetpp::cValue DtnTransportHeaderDescriptor::getFieldValue(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldValue(object,field,i);
        field -= base->getFieldCount();
    }
    DtnTransportHeader *pp = omnetpp::fromAnyPtr<DtnTransportHeader>(object); (void)pp;
    switch (field) {
        case FIELD_bundlesNumber: return pp->getBundlesNumber();
        case FIELD_destinationEid: return pp->getDestinationEid();
        case FIELD_size: return pp->getSize();
        case FIELD_ttl: return pp->getTtl();
        case FIELD_interval: return pp->getInterval();
        default: throw omnetpp::cRuntimeError("Cannot return field %d of class 'DtnTransportHeader' as cValue -- field index out of range?", field);
    }
}

void DtnTransportHeaderDescriptor::setFieldValue(omnetpp::any_ptr object, int field, int i, const omnetpp::cValue& value) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldValue(object, field, i, value);
            return;
        }
        field -= base->getFieldCount();
    }
    DtnTransportHeader *pp = omnetpp::fromAnyPtr<DtnTransportHeader>(object); (void)pp;
    switch (field) {
        case FIELD_bundlesNumber: pp->setBundlesNumber(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_destinationEid: pp->setDestinationEid(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_size: pp->setSize(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_ttl: pp->setTtl(value.doubleValue()); break;
        case FIELD_interval: pp->setInterval(value.doubleValue()); break;
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'DtnTransportHeader'", field);
    }
}

const char *DtnTransportHeaderDescriptor::getFieldStructName(int field) const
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

omnetpp::any_ptr DtnTransportHeaderDescriptor::getFieldStructValuePointer(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldStructValuePointer(object, field, i);
        field -= base->getFieldCount();
    }
    DtnTransportHeader *pp = omnetpp::fromAnyPtr<DtnTransportHeader>(object); (void)pp;
    switch (field) {
        default: return omnetpp::any_ptr(nullptr);
    }
}

void DtnTransportHeaderDescriptor::setFieldStructValuePointer(omnetpp::any_ptr object, int field, int i, omnetpp::any_ptr ptr) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldStructValuePointer(object, field, i, ptr);
            return;
        }
        field -= base->getFieldCount();
    }
    DtnTransportHeader *pp = omnetpp::fromAnyPtr<DtnTransportHeader>(object); (void)pp;
    switch (field) {
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'DtnTransportHeader'", field);
    }
}

}  // namespace inet

namespace omnetpp {

}  // namespace omnetpp

