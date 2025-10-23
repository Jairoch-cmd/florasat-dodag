//
// Generated file, do not edit! Created by opp_msgtool 6.0 from src/Nodes/_10_Terminal/_20_Data_Link/LoRa/DQ/DQFrame.msg.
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
#include "DQFrame_m.h"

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

Register_Class(DQFrame)

DQFrame::DQFrame() : ::flora::MacFrameBase()
{
}

DQFrame::DQFrame(const DQFrame& other) : ::flora::MacFrameBase(other)
{
    copy(other);
}

DQFrame::~DQFrame()
{
}

DQFrame& DQFrame::operator=(const DQFrame& other)
{
    if (this == &other) return *this;
    ::flora::MacFrameBase::operator=(other);
    copy(other);
    return *this;
}

void DQFrame::copy(const DQFrame& other)
{
    this->kind = other.kind;
    for (size_t i = 0; i < 51; i++) {
        this->contentionSlots[i] = other.contentionSlots[i];
    }
    this->queuedAt = other.queuedAt;
}

void DQFrame::parsimPack(omnetpp::cCommBuffer *b) const
{
    ::flora::MacFrameBase::parsimPack(b);
    doParsimPacking(b,this->kind);
    doParsimArrayPacking(b,this->contentionSlots,51);
    doParsimPacking(b,this->queuedAt);
}

void DQFrame::parsimUnpack(omnetpp::cCommBuffer *b)
{
    ::flora::MacFrameBase::parsimUnpack(b);
    doParsimUnpacking(b,this->kind);
    doParsimArrayUnpacking(b,this->contentionSlots,51);
    doParsimUnpacking(b,this->queuedAt);
}

int DQFrame::getKind() const
{
    return this->kind;
}

void DQFrame::setKind(int kind)
{
    handleChange();
    this->kind = kind;
}

size_t DQFrame::getContentionSlotsArraySize() const
{
    return 51;
}

int DQFrame::getContentionSlots(size_t k) const
{
    if (k >= 51) throw omnetpp::cRuntimeError("Array of size %lu indexed by %lu", (unsigned long)51, (unsigned long)k);
    return this->contentionSlots[k];
}

void DQFrame::setContentionSlots(size_t k, int contentionSlots)
{
    if (k >= 51) throw omnetpp::cRuntimeError("Array of size %lu indexed by %lu", (unsigned long)51, (unsigned long)k);
    handleChange();
    this->contentionSlots[k] = contentionSlots;
}

double DQFrame::getQueuedAt() const
{
    return this->queuedAt;
}

void DQFrame::setQueuedAt(double queuedAt)
{
    handleChange();
    this->queuedAt = queuedAt;
}

class DQFrameDescriptor : public omnetpp::cClassDescriptor
{
  private:
    mutable const char **propertyNames;
    enum FieldConstants {
        FIELD_kind,
        FIELD_contentionSlots,
        FIELD_queuedAt,
    };
  public:
    DQFrameDescriptor();
    virtual ~DQFrameDescriptor();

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

Register_ClassDescriptor(DQFrameDescriptor)

DQFrameDescriptor::DQFrameDescriptor() : omnetpp::cClassDescriptor(omnetpp::opp_typename(typeid(flora::DQFrame)), "flora::MacFrameBase")
{
    propertyNames = nullptr;
}

DQFrameDescriptor::~DQFrameDescriptor()
{
    delete[] propertyNames;
}

bool DQFrameDescriptor::doesSupport(omnetpp::cObject *obj) const
{
    return dynamic_cast<DQFrame *>(obj)!=nullptr;
}

const char **DQFrameDescriptor::getPropertyNames() const
{
    if (!propertyNames) {
        static const char *names[] = {  nullptr };
        omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
        const char **baseNames = base ? base->getPropertyNames() : nullptr;
        propertyNames = mergeLists(baseNames, names);
    }
    return propertyNames;
}

const char *DQFrameDescriptor::getProperty(const char *propertyName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    return base ? base->getProperty(propertyName) : nullptr;
}

int DQFrameDescriptor::getFieldCount() const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    return base ? 3+base->getFieldCount() : 3;
}

unsigned int DQFrameDescriptor::getFieldTypeFlags(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldTypeFlags(field);
        field -= base->getFieldCount();
    }
    static unsigned int fieldTypeFlags[] = {
        FD_ISEDITABLE,    // FIELD_kind
        FD_ISARRAY | FD_ISEDITABLE,    // FIELD_contentionSlots
        FD_ISEDITABLE,    // FIELD_queuedAt
    };
    return (field >= 0 && field < 3) ? fieldTypeFlags[field] : 0;
}

const char *DQFrameDescriptor::getFieldName(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldName(field);
        field -= base->getFieldCount();
    }
    static const char *fieldNames[] = {
        "kind",
        "contentionSlots",
        "queuedAt",
    };
    return (field >= 0 && field < 3) ? fieldNames[field] : nullptr;
}

int DQFrameDescriptor::findField(const char *fieldName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    int baseIndex = base ? base->getFieldCount() : 0;
    if (strcmp(fieldName, "kind") == 0) return baseIndex + 0;
    if (strcmp(fieldName, "contentionSlots") == 0) return baseIndex + 1;
    if (strcmp(fieldName, "queuedAt") == 0) return baseIndex + 2;
    return base ? base->findField(fieldName) : -1;
}

const char *DQFrameDescriptor::getFieldTypeString(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldTypeString(field);
        field -= base->getFieldCount();
    }
    static const char *fieldTypeStrings[] = {
        "int",    // FIELD_kind
        "int",    // FIELD_contentionSlots
        "double",    // FIELD_queuedAt
    };
    return (field >= 0 && field < 3) ? fieldTypeStrings[field] : nullptr;
}

const char **DQFrameDescriptor::getFieldPropertyNames(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldPropertyNames(field);
        field -= base->getFieldCount();
    }
    switch (field) {
        case FIELD_kind: {
            static const char *names[] = { "enum", "enum",  nullptr };
            return names;
        }
        default: return nullptr;
    }
}

const char *DQFrameDescriptor::getFieldProperty(int field, const char *propertyName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldProperty(field, propertyName);
        field -= base->getFieldCount();
    }
    switch (field) {
        case FIELD_kind:
            if (!strcmp(propertyName, "enum")) return "FrameKind";
            if (!strcmp(propertyName, "enum")) return "flora::FrameKind";
            return nullptr;
        default: return nullptr;
    }
}

int DQFrameDescriptor::getFieldArraySize(omnetpp::any_ptr object, int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldArraySize(object, field);
        field -= base->getFieldCount();
    }
    DQFrame *pp = omnetpp::fromAnyPtr<DQFrame>(object); (void)pp;
    switch (field) {
        case FIELD_contentionSlots: return 51;
        default: return 0;
    }
}

void DQFrameDescriptor::setFieldArraySize(omnetpp::any_ptr object, int field, int size) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldArraySize(object, field, size);
            return;
        }
        field -= base->getFieldCount();
    }
    DQFrame *pp = omnetpp::fromAnyPtr<DQFrame>(object); (void)pp;
    switch (field) {
        default: throw omnetpp::cRuntimeError("Cannot set array size of field %d of class 'DQFrame'", field);
    }
}

const char *DQFrameDescriptor::getFieldDynamicTypeString(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldDynamicTypeString(object,field,i);
        field -= base->getFieldCount();
    }
    DQFrame *pp = omnetpp::fromAnyPtr<DQFrame>(object); (void)pp;
    switch (field) {
        default: return nullptr;
    }
}

std::string DQFrameDescriptor::getFieldValueAsString(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldValueAsString(object,field,i);
        field -= base->getFieldCount();
    }
    DQFrame *pp = omnetpp::fromAnyPtr<DQFrame>(object); (void)pp;
    switch (field) {
        case FIELD_kind: return enum2string(pp->getKind(), "flora::FrameKind");
        case FIELD_contentionSlots: return long2string(pp->getContentionSlots(i));
        case FIELD_queuedAt: return double2string(pp->getQueuedAt());
        default: return "";
    }
}

void DQFrameDescriptor::setFieldValueAsString(omnetpp::any_ptr object, int field, int i, const char *value) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldValueAsString(object, field, i, value);
            return;
        }
        field -= base->getFieldCount();
    }
    DQFrame *pp = omnetpp::fromAnyPtr<DQFrame>(object); (void)pp;
    switch (field) {
        case FIELD_kind: pp->setKind((flora::FrameKind)string2enum(value, "flora::FrameKind")); break;
        case FIELD_contentionSlots: pp->setContentionSlots(i,string2long(value)); break;
        case FIELD_queuedAt: pp->setQueuedAt(string2double(value)); break;
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'DQFrame'", field);
    }
}

omnetpp::cValue DQFrameDescriptor::getFieldValue(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldValue(object,field,i);
        field -= base->getFieldCount();
    }
    DQFrame *pp = omnetpp::fromAnyPtr<DQFrame>(object); (void)pp;
    switch (field) {
        case FIELD_kind: return pp->getKind();
        case FIELD_contentionSlots: return pp->getContentionSlots(i);
        case FIELD_queuedAt: return pp->getQueuedAt();
        default: throw omnetpp::cRuntimeError("Cannot return field %d of class 'DQFrame' as cValue -- field index out of range?", field);
    }
}

void DQFrameDescriptor::setFieldValue(omnetpp::any_ptr object, int field, int i, const omnetpp::cValue& value) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldValue(object, field, i, value);
            return;
        }
        field -= base->getFieldCount();
    }
    DQFrame *pp = omnetpp::fromAnyPtr<DQFrame>(object); (void)pp;
    switch (field) {
        case FIELD_kind: pp->setKind((flora::FrameKind)value.intValue()); break;
        case FIELD_contentionSlots: pp->setContentionSlots(i,omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_queuedAt: pp->setQueuedAt(value.doubleValue()); break;
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'DQFrame'", field);
    }
}

const char *DQFrameDescriptor::getFieldStructName(int field) const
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

omnetpp::any_ptr DQFrameDescriptor::getFieldStructValuePointer(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldStructValuePointer(object, field, i);
        field -= base->getFieldCount();
    }
    DQFrame *pp = omnetpp::fromAnyPtr<DQFrame>(object); (void)pp;
    switch (field) {
        default: return omnetpp::any_ptr(nullptr);
    }
}

void DQFrameDescriptor::setFieldStructValuePointer(omnetpp::any_ptr object, int field, int i, omnetpp::any_ptr ptr) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldStructValuePointer(object, field, i, ptr);
            return;
        }
        field -= base->getFieldCount();
    }
    DQFrame *pp = omnetpp::fromAnyPtr<DQFrame>(object); (void)pp;
    switch (field) {
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'DQFrame'", field);
    }
}

Register_Enum(flora::FrameKind, (flora::FrameKind::DQ_ARS, flora::FrameKind::DQ_DATA, flora::FrameKind::DQ_FBP));

Register_Enum(flora::SlotKind, (flora::SlotKind::DQ_EMPTY, flora::SlotKind::DQ_SUCCESS, flora::SlotKind::DQ_COLLISION));

}  // namespace flora

namespace omnetpp {

}  // namespace omnetpp

