//
// Generated file, do not edit! Created by opp_msgtool 6.0 from src/Nodes/_10_Terminal/_20_Data_Link/LoRa/RESSIoT/RESSIoTFrame.msg.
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
#include "RESSIoTFrame_m.h"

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

Register_Class(RESSIoTFrame)

RESSIoTFrame::RESSIoTFrame() : ::flora::MacFrameBase()
{
}

RESSIoTFrame::RESSIoTFrame(const RESSIoTFrame& other) : ::flora::MacFrameBase(other)
{
    copy(other);
}

RESSIoTFrame::~RESSIoTFrame()
{
}

RESSIoTFrame& RESSIoTFrame::operator=(const RESSIoTFrame& other)
{
    if (this == &other) return *this;
    ::flora::MacFrameBase::operator=(other);
    copy(other);
    return *this;
}

void RESSIoTFrame::copy(const RESSIoTFrame& other)
{
    this->srcId = other.srcId;
    this->pktKind = other.pktKind;
    this->ctsCount = other.ctsCount;
    for (size_t i = 0; i < 10; i++) {
        this->clearToSendIds[i] = other.clearToSendIds[i];
    }
    this->queuedAt = other.queuedAt;
}

void RESSIoTFrame::parsimPack(omnetpp::cCommBuffer *b) const
{
    ::flora::MacFrameBase::parsimPack(b);
    doParsimPacking(b,this->srcId);
    doParsimPacking(b,this->pktKind);
    doParsimPacking(b,this->ctsCount);
    doParsimArrayPacking(b,this->clearToSendIds,10);
    doParsimPacking(b,this->queuedAt);
}

void RESSIoTFrame::parsimUnpack(omnetpp::cCommBuffer *b)
{
    ::flora::MacFrameBase::parsimUnpack(b);
    doParsimUnpacking(b,this->srcId);
    doParsimUnpacking(b,this->pktKind);
    doParsimUnpacking(b,this->ctsCount);
    doParsimArrayUnpacking(b,this->clearToSendIds,10);
    doParsimUnpacking(b,this->queuedAt);
}

int RESSIoTFrame::getSrcId() const
{
    return this->srcId;
}

void RESSIoTFrame::setSrcId(int srcId)
{
    handleChange();
    this->srcId = srcId;
}

int RESSIoTFrame::getPktKind() const
{
    return this->pktKind;
}

void RESSIoTFrame::setPktKind(int pktKind)
{
    handleChange();
    this->pktKind = pktKind;
}

int RESSIoTFrame::getCtsCount() const
{
    return this->ctsCount;
}

void RESSIoTFrame::setCtsCount(int ctsCount)
{
    handleChange();
    this->ctsCount = ctsCount;
}

size_t RESSIoTFrame::getClearToSendIdsArraySize() const
{
    return 10;
}

int RESSIoTFrame::getClearToSendIds(size_t k) const
{
    if (k >= 10) throw omnetpp::cRuntimeError("Array of size %lu indexed by %lu", (unsigned long)10, (unsigned long)k);
    return this->clearToSendIds[k];
}

void RESSIoTFrame::setClearToSendIds(size_t k, int clearToSendIds)
{
    if (k >= 10) throw omnetpp::cRuntimeError("Array of size %lu indexed by %lu", (unsigned long)10, (unsigned long)k);
    handleChange();
    this->clearToSendIds[k] = clearToSendIds;
}

double RESSIoTFrame::getQueuedAt() const
{
    return this->queuedAt;
}

void RESSIoTFrame::setQueuedAt(double queuedAt)
{
    handleChange();
    this->queuedAt = queuedAt;
}

class RESSIoTFrameDescriptor : public omnetpp::cClassDescriptor
{
  private:
    mutable const char **propertyNames;
    enum FieldConstants {
        FIELD_srcId,
        FIELD_pktKind,
        FIELD_ctsCount,
        FIELD_clearToSendIds,
        FIELD_queuedAt,
    };
  public:
    RESSIoTFrameDescriptor();
    virtual ~RESSIoTFrameDescriptor();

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

Register_ClassDescriptor(RESSIoTFrameDescriptor)

RESSIoTFrameDescriptor::RESSIoTFrameDescriptor() : omnetpp::cClassDescriptor(omnetpp::opp_typename(typeid(flora::RESSIoTFrame)), "flora::MacFrameBase")
{
    propertyNames = nullptr;
}

RESSIoTFrameDescriptor::~RESSIoTFrameDescriptor()
{
    delete[] propertyNames;
}

bool RESSIoTFrameDescriptor::doesSupport(omnetpp::cObject *obj) const
{
    return dynamic_cast<RESSIoTFrame *>(obj)!=nullptr;
}

const char **RESSIoTFrameDescriptor::getPropertyNames() const
{
    if (!propertyNames) {
        static const char *names[] = {  nullptr };
        omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
        const char **baseNames = base ? base->getPropertyNames() : nullptr;
        propertyNames = mergeLists(baseNames, names);
    }
    return propertyNames;
}

const char *RESSIoTFrameDescriptor::getProperty(const char *propertyName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    return base ? base->getProperty(propertyName) : nullptr;
}

int RESSIoTFrameDescriptor::getFieldCount() const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    return base ? 5+base->getFieldCount() : 5;
}

unsigned int RESSIoTFrameDescriptor::getFieldTypeFlags(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldTypeFlags(field);
        field -= base->getFieldCount();
    }
    static unsigned int fieldTypeFlags[] = {
        FD_ISEDITABLE,    // FIELD_srcId
        FD_ISEDITABLE,    // FIELD_pktKind
        FD_ISEDITABLE,    // FIELD_ctsCount
        FD_ISARRAY | FD_ISEDITABLE,    // FIELD_clearToSendIds
        FD_ISEDITABLE,    // FIELD_queuedAt
    };
    return (field >= 0 && field < 5) ? fieldTypeFlags[field] : 0;
}

const char *RESSIoTFrameDescriptor::getFieldName(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldName(field);
        field -= base->getFieldCount();
    }
    static const char *fieldNames[] = {
        "srcId",
        "pktKind",
        "ctsCount",
        "clearToSendIds",
        "queuedAt",
    };
    return (field >= 0 && field < 5) ? fieldNames[field] : nullptr;
}

int RESSIoTFrameDescriptor::findField(const char *fieldName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    int baseIndex = base ? base->getFieldCount() : 0;
    if (strcmp(fieldName, "srcId") == 0) return baseIndex + 0;
    if (strcmp(fieldName, "pktKind") == 0) return baseIndex + 1;
    if (strcmp(fieldName, "ctsCount") == 0) return baseIndex + 2;
    if (strcmp(fieldName, "clearToSendIds") == 0) return baseIndex + 3;
    if (strcmp(fieldName, "queuedAt") == 0) return baseIndex + 4;
    return base ? base->findField(fieldName) : -1;
}

const char *RESSIoTFrameDescriptor::getFieldTypeString(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldTypeString(field);
        field -= base->getFieldCount();
    }
    static const char *fieldTypeStrings[] = {
        "int",    // FIELD_srcId
        "int",    // FIELD_pktKind
        "int",    // FIELD_ctsCount
        "int",    // FIELD_clearToSendIds
        "double",    // FIELD_queuedAt
    };
    return (field >= 0 && field < 5) ? fieldTypeStrings[field] : nullptr;
}

const char **RESSIoTFrameDescriptor::getFieldPropertyNames(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldPropertyNames(field);
        field -= base->getFieldCount();
    }
    switch (field) {
        case FIELD_pktKind: {
            static const char *names[] = { "enum", "enum",  nullptr };
            return names;
        }
        default: return nullptr;
    }
}

const char *RESSIoTFrameDescriptor::getFieldProperty(int field, const char *propertyName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldProperty(field, propertyName);
        field -= base->getFieldCount();
    }
    switch (field) {
        case FIELD_pktKind:
            if (!strcmp(propertyName, "enum")) return "FrameType";
            if (!strcmp(propertyName, "enum")) return "flora::FrameType";
            return nullptr;
        default: return nullptr;
    }
}

int RESSIoTFrameDescriptor::getFieldArraySize(omnetpp::any_ptr object, int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldArraySize(object, field);
        field -= base->getFieldCount();
    }
    RESSIoTFrame *pp = omnetpp::fromAnyPtr<RESSIoTFrame>(object); (void)pp;
    switch (field) {
        case FIELD_clearToSendIds: return 10;
        default: return 0;
    }
}

void RESSIoTFrameDescriptor::setFieldArraySize(omnetpp::any_ptr object, int field, int size) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldArraySize(object, field, size);
            return;
        }
        field -= base->getFieldCount();
    }
    RESSIoTFrame *pp = omnetpp::fromAnyPtr<RESSIoTFrame>(object); (void)pp;
    switch (field) {
        default: throw omnetpp::cRuntimeError("Cannot set array size of field %d of class 'RESSIoTFrame'", field);
    }
}

const char *RESSIoTFrameDescriptor::getFieldDynamicTypeString(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldDynamicTypeString(object,field,i);
        field -= base->getFieldCount();
    }
    RESSIoTFrame *pp = omnetpp::fromAnyPtr<RESSIoTFrame>(object); (void)pp;
    switch (field) {
        default: return nullptr;
    }
}

std::string RESSIoTFrameDescriptor::getFieldValueAsString(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldValueAsString(object,field,i);
        field -= base->getFieldCount();
    }
    RESSIoTFrame *pp = omnetpp::fromAnyPtr<RESSIoTFrame>(object); (void)pp;
    switch (field) {
        case FIELD_srcId: return long2string(pp->getSrcId());
        case FIELD_pktKind: return enum2string(pp->getPktKind(), "flora::FrameType");
        case FIELD_ctsCount: return long2string(pp->getCtsCount());
        case FIELD_clearToSendIds: return long2string(pp->getClearToSendIds(i));
        case FIELD_queuedAt: return double2string(pp->getQueuedAt());
        default: return "";
    }
}

void RESSIoTFrameDescriptor::setFieldValueAsString(omnetpp::any_ptr object, int field, int i, const char *value) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldValueAsString(object, field, i, value);
            return;
        }
        field -= base->getFieldCount();
    }
    RESSIoTFrame *pp = omnetpp::fromAnyPtr<RESSIoTFrame>(object); (void)pp;
    switch (field) {
        case FIELD_srcId: pp->setSrcId(string2long(value)); break;
        case FIELD_pktKind: pp->setPktKind((flora::FrameType)string2enum(value, "flora::FrameType")); break;
        case FIELD_ctsCount: pp->setCtsCount(string2long(value)); break;
        case FIELD_clearToSendIds: pp->setClearToSendIds(i,string2long(value)); break;
        case FIELD_queuedAt: pp->setQueuedAt(string2double(value)); break;
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'RESSIoTFrame'", field);
    }
}

omnetpp::cValue RESSIoTFrameDescriptor::getFieldValue(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldValue(object,field,i);
        field -= base->getFieldCount();
    }
    RESSIoTFrame *pp = omnetpp::fromAnyPtr<RESSIoTFrame>(object); (void)pp;
    switch (field) {
        case FIELD_srcId: return pp->getSrcId();
        case FIELD_pktKind: return pp->getPktKind();
        case FIELD_ctsCount: return pp->getCtsCount();
        case FIELD_clearToSendIds: return pp->getClearToSendIds(i);
        case FIELD_queuedAt: return pp->getQueuedAt();
        default: throw omnetpp::cRuntimeError("Cannot return field %d of class 'RESSIoTFrame' as cValue -- field index out of range?", field);
    }
}

void RESSIoTFrameDescriptor::setFieldValue(omnetpp::any_ptr object, int field, int i, const omnetpp::cValue& value) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldValue(object, field, i, value);
            return;
        }
        field -= base->getFieldCount();
    }
    RESSIoTFrame *pp = omnetpp::fromAnyPtr<RESSIoTFrame>(object); (void)pp;
    switch (field) {
        case FIELD_srcId: pp->setSrcId(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_pktKind: pp->setPktKind((flora::FrameType)value.intValue()); break;
        case FIELD_ctsCount: pp->setCtsCount(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_clearToSendIds: pp->setClearToSendIds(i,omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_queuedAt: pp->setQueuedAt(value.doubleValue()); break;
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'RESSIoTFrame'", field);
    }
}

const char *RESSIoTFrameDescriptor::getFieldStructName(int field) const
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

omnetpp::any_ptr RESSIoTFrameDescriptor::getFieldStructValuePointer(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldStructValuePointer(object, field, i);
        field -= base->getFieldCount();
    }
    RESSIoTFrame *pp = omnetpp::fromAnyPtr<RESSIoTFrame>(object); (void)pp;
    switch (field) {
        default: return omnetpp::any_ptr(nullptr);
    }
}

void RESSIoTFrameDescriptor::setFieldStructValuePointer(omnetpp::any_ptr object, int field, int i, omnetpp::any_ptr ptr) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldStructValuePointer(object, field, i, ptr);
            return;
        }
        field -= base->getFieldCount();
    }
    RESSIoTFrame *pp = omnetpp::fromAnyPtr<RESSIoTFrame>(object); (void)pp;
    switch (field) {
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'RESSIoTFrame'", field);
    }
}

Register_Enum(flora::FrameType, (flora::FrameType::RESSIOT_BEACON, flora::FrameType::RESSIOT_RTS, flora::FrameType::RESSIOT_VCTS, flora::FrameType::RESSIOT_DATA));

}  // namespace flora

namespace omnetpp {

}  // namespace omnetpp

