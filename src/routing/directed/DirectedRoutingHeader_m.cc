//
// Generated file, do not edit! Created by opp_msgtool 6.0 from routing/directed/DirectedRoutingHeader.msg.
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
#include "DirectedRoutingHeader_m.h"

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
namespace routing {
namespace directed {

Register_Class(DirectedRoutingHeader)

DirectedRoutingHeader::DirectedRoutingHeader() : ::inet::FieldsChunk()
{
}

DirectedRoutingHeader::DirectedRoutingHeader(const DirectedRoutingHeader& other) : ::inet::FieldsChunk(other)
{
    copy(other);
}

DirectedRoutingHeader::~DirectedRoutingHeader()
{
    delete [] this->route;
}

DirectedRoutingHeader& DirectedRoutingHeader::operator=(const DirectedRoutingHeader& other)
{
    if (this == &other) return *this;
    ::inet::FieldsChunk::operator=(other);
    copy(other);
    return *this;
}

void DirectedRoutingHeader::copy(const DirectedRoutingHeader& other)
{
    this->dstGs = other.dstGs;
    this->dstSat = other.dstSat;
    this->hop = other.hop;
    delete [] this->route;
    this->route = (other.route_arraysize==0) ? nullptr : new int[other.route_arraysize];
    route_arraysize = other.route_arraysize;
    for (size_t i = 0; i < route_arraysize; i++) {
        this->route[i] = other.route[i];
    }
}

void DirectedRoutingHeader::parsimPack(omnetpp::cCommBuffer *b) const
{
    ::inet::FieldsChunk::parsimPack(b);
    doParsimPacking(b,this->dstGs);
    doParsimPacking(b,this->dstSat);
    doParsimPacking(b,this->hop);
    b->pack(route_arraysize);
    doParsimArrayPacking(b,this->route,route_arraysize);
}

void DirectedRoutingHeader::parsimUnpack(omnetpp::cCommBuffer *b)
{
    ::inet::FieldsChunk::parsimUnpack(b);
    doParsimUnpacking(b,this->dstGs);
    doParsimUnpacking(b,this->dstSat);
    doParsimUnpacking(b,this->hop);
    delete [] this->route;
    b->unpack(route_arraysize);
    if (route_arraysize == 0) {
        this->route = nullptr;
    } else {
        this->route = new int[route_arraysize];
        doParsimArrayUnpacking(b,this->route,route_arraysize);
    }
}

int DirectedRoutingHeader::getDstGs() const
{
    return this->dstGs;
}

void DirectedRoutingHeader::setDstGs(int dstGs)
{
    handleChange();
    this->dstGs = dstGs;
}

int DirectedRoutingHeader::getDstSat() const
{
    return this->dstSat;
}

void DirectedRoutingHeader::setDstSat(int dstSat)
{
    handleChange();
    this->dstSat = dstSat;
}

int DirectedRoutingHeader::getHop() const
{
    return this->hop;
}

void DirectedRoutingHeader::setHop(int hop)
{
    handleChange();
    this->hop = hop;
}

size_t DirectedRoutingHeader::getRouteArraySize() const
{
    return route_arraysize;
}

int DirectedRoutingHeader::getRoute(size_t k) const
{
    if (k >= route_arraysize) throw omnetpp::cRuntimeError("Array of size %lu indexed by %lu", (unsigned long)route_arraysize, (unsigned long)k);
    return this->route[k];
}

void DirectedRoutingHeader::setRouteArraySize(size_t newSize)
{
    handleChange();
    int *route2 = (newSize==0) ? nullptr : new int[newSize];
    size_t minSize = route_arraysize < newSize ? route_arraysize : newSize;
    for (size_t i = 0; i < minSize; i++)
        route2[i] = this->route[i];
    for (size_t i = minSize; i < newSize; i++)
        route2[i] = 0;
    delete [] this->route;
    this->route = route2;
    route_arraysize = newSize;
}

void DirectedRoutingHeader::setRoute(size_t k, int route)
{
    if (k >= route_arraysize) throw omnetpp::cRuntimeError("Array of size %lu indexed by %lu", (unsigned long)route_arraysize, (unsigned long)k);
    handleChange();
    this->route[k] = route;
}

void DirectedRoutingHeader::insertRoute(size_t k, int route)
{
    if (k > route_arraysize) throw omnetpp::cRuntimeError("Array of size %lu indexed by %lu", (unsigned long)route_arraysize, (unsigned long)k);
    handleChange();
    size_t newSize = route_arraysize + 1;
    int *route2 = new int[newSize];
    size_t i;
    for (i = 0; i < k; i++)
        route2[i] = this->route[i];
    route2[k] = route;
    for (i = k + 1; i < newSize; i++)
        route2[i] = this->route[i-1];
    delete [] this->route;
    this->route = route2;
    route_arraysize = newSize;
}

void DirectedRoutingHeader::appendRoute(int route)
{
    insertRoute(route_arraysize, route);
}

void DirectedRoutingHeader::eraseRoute(size_t k)
{
    if (k >= route_arraysize) throw omnetpp::cRuntimeError("Array of size %lu indexed by %lu", (unsigned long)route_arraysize, (unsigned long)k);
    handleChange();
    size_t newSize = route_arraysize - 1;
    int *route2 = (newSize == 0) ? nullptr : new int[newSize];
    size_t i;
    for (i = 0; i < k; i++)
        route2[i] = this->route[i];
    for (i = k; i < newSize; i++)
        route2[i] = this->route[i+1];
    delete [] this->route;
    this->route = route2;
    route_arraysize = newSize;
}

class DirectedRoutingHeaderDescriptor : public omnetpp::cClassDescriptor
{
  private:
    mutable const char **propertyNames;
    enum FieldConstants {
        FIELD_dstGs,
        FIELD_dstSat,
        FIELD_hop,
        FIELD_route,
    };
  public:
    DirectedRoutingHeaderDescriptor();
    virtual ~DirectedRoutingHeaderDescriptor();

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

Register_ClassDescriptor(DirectedRoutingHeaderDescriptor)

DirectedRoutingHeaderDescriptor::DirectedRoutingHeaderDescriptor() : omnetpp::cClassDescriptor(omnetpp::opp_typename(typeid(flora::routing::directed::DirectedRoutingHeader)), "inet::FieldsChunk")
{
    propertyNames = nullptr;
}

DirectedRoutingHeaderDescriptor::~DirectedRoutingHeaderDescriptor()
{
    delete[] propertyNames;
}

bool DirectedRoutingHeaderDescriptor::doesSupport(omnetpp::cObject *obj) const
{
    return dynamic_cast<DirectedRoutingHeader *>(obj)!=nullptr;
}

const char **DirectedRoutingHeaderDescriptor::getPropertyNames() const
{
    if (!propertyNames) {
        static const char *names[] = {  nullptr };
        omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
        const char **baseNames = base ? base->getPropertyNames() : nullptr;
        propertyNames = mergeLists(baseNames, names);
    }
    return propertyNames;
}

const char *DirectedRoutingHeaderDescriptor::getProperty(const char *propertyName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    return base ? base->getProperty(propertyName) : nullptr;
}

int DirectedRoutingHeaderDescriptor::getFieldCount() const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    return base ? 4+base->getFieldCount() : 4;
}

unsigned int DirectedRoutingHeaderDescriptor::getFieldTypeFlags(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldTypeFlags(field);
        field -= base->getFieldCount();
    }
    static unsigned int fieldTypeFlags[] = {
        FD_ISEDITABLE,    // FIELD_dstGs
        FD_ISEDITABLE,    // FIELD_dstSat
        FD_ISEDITABLE,    // FIELD_hop
        FD_ISARRAY | FD_ISEDITABLE | FD_ISRESIZABLE,    // FIELD_route
    };
    return (field >= 0 && field < 4) ? fieldTypeFlags[field] : 0;
}

const char *DirectedRoutingHeaderDescriptor::getFieldName(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldName(field);
        field -= base->getFieldCount();
    }
    static const char *fieldNames[] = {
        "dstGs",
        "dstSat",
        "hop",
        "route",
    };
    return (field >= 0 && field < 4) ? fieldNames[field] : nullptr;
}

int DirectedRoutingHeaderDescriptor::findField(const char *fieldName) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    int baseIndex = base ? base->getFieldCount() : 0;
    if (strcmp(fieldName, "dstGs") == 0) return baseIndex + 0;
    if (strcmp(fieldName, "dstSat") == 0) return baseIndex + 1;
    if (strcmp(fieldName, "hop") == 0) return baseIndex + 2;
    if (strcmp(fieldName, "route") == 0) return baseIndex + 3;
    return base ? base->findField(fieldName) : -1;
}

const char *DirectedRoutingHeaderDescriptor::getFieldTypeString(int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldTypeString(field);
        field -= base->getFieldCount();
    }
    static const char *fieldTypeStrings[] = {
        "int",    // FIELD_dstGs
        "int",    // FIELD_dstSat
        "int",    // FIELD_hop
        "int",    // FIELD_route
    };
    return (field >= 0 && field < 4) ? fieldTypeStrings[field] : nullptr;
}

const char **DirectedRoutingHeaderDescriptor::getFieldPropertyNames(int field) const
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

const char *DirectedRoutingHeaderDescriptor::getFieldProperty(int field, const char *propertyName) const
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

int DirectedRoutingHeaderDescriptor::getFieldArraySize(omnetpp::any_ptr object, int field) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldArraySize(object, field);
        field -= base->getFieldCount();
    }
    DirectedRoutingHeader *pp = omnetpp::fromAnyPtr<DirectedRoutingHeader>(object); (void)pp;
    switch (field) {
        case FIELD_route: return pp->getRouteArraySize();
        default: return 0;
    }
}

void DirectedRoutingHeaderDescriptor::setFieldArraySize(omnetpp::any_ptr object, int field, int size) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldArraySize(object, field, size);
            return;
        }
        field -= base->getFieldCount();
    }
    DirectedRoutingHeader *pp = omnetpp::fromAnyPtr<DirectedRoutingHeader>(object); (void)pp;
    switch (field) {
        case FIELD_route: pp->setRouteArraySize(size); break;
        default: throw omnetpp::cRuntimeError("Cannot set array size of field %d of class 'DirectedRoutingHeader'", field);
    }
}

const char *DirectedRoutingHeaderDescriptor::getFieldDynamicTypeString(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldDynamicTypeString(object,field,i);
        field -= base->getFieldCount();
    }
    DirectedRoutingHeader *pp = omnetpp::fromAnyPtr<DirectedRoutingHeader>(object); (void)pp;
    switch (field) {
        default: return nullptr;
    }
}

std::string DirectedRoutingHeaderDescriptor::getFieldValueAsString(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldValueAsString(object,field,i);
        field -= base->getFieldCount();
    }
    DirectedRoutingHeader *pp = omnetpp::fromAnyPtr<DirectedRoutingHeader>(object); (void)pp;
    switch (field) {
        case FIELD_dstGs: return long2string(pp->getDstGs());
        case FIELD_dstSat: return long2string(pp->getDstSat());
        case FIELD_hop: return long2string(pp->getHop());
        case FIELD_route: return long2string(pp->getRoute(i));
        default: return "";
    }
}

void DirectedRoutingHeaderDescriptor::setFieldValueAsString(omnetpp::any_ptr object, int field, int i, const char *value) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldValueAsString(object, field, i, value);
            return;
        }
        field -= base->getFieldCount();
    }
    DirectedRoutingHeader *pp = omnetpp::fromAnyPtr<DirectedRoutingHeader>(object); (void)pp;
    switch (field) {
        case FIELD_dstGs: pp->setDstGs(string2long(value)); break;
        case FIELD_dstSat: pp->setDstSat(string2long(value)); break;
        case FIELD_hop: pp->setHop(string2long(value)); break;
        case FIELD_route: pp->setRoute(i,string2long(value)); break;
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'DirectedRoutingHeader'", field);
    }
}

omnetpp::cValue DirectedRoutingHeaderDescriptor::getFieldValue(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldValue(object,field,i);
        field -= base->getFieldCount();
    }
    DirectedRoutingHeader *pp = omnetpp::fromAnyPtr<DirectedRoutingHeader>(object); (void)pp;
    switch (field) {
        case FIELD_dstGs: return pp->getDstGs();
        case FIELD_dstSat: return pp->getDstSat();
        case FIELD_hop: return pp->getHop();
        case FIELD_route: return pp->getRoute(i);
        default: throw omnetpp::cRuntimeError("Cannot return field %d of class 'DirectedRoutingHeader' as cValue -- field index out of range?", field);
    }
}

void DirectedRoutingHeaderDescriptor::setFieldValue(omnetpp::any_ptr object, int field, int i, const omnetpp::cValue& value) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldValue(object, field, i, value);
            return;
        }
        field -= base->getFieldCount();
    }
    DirectedRoutingHeader *pp = omnetpp::fromAnyPtr<DirectedRoutingHeader>(object); (void)pp;
    switch (field) {
        case FIELD_dstGs: pp->setDstGs(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_dstSat: pp->setDstSat(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_hop: pp->setHop(omnetpp::checked_int_cast<int>(value.intValue())); break;
        case FIELD_route: pp->setRoute(i,omnetpp::checked_int_cast<int>(value.intValue())); break;
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'DirectedRoutingHeader'", field);
    }
}

const char *DirectedRoutingHeaderDescriptor::getFieldStructName(int field) const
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

omnetpp::any_ptr DirectedRoutingHeaderDescriptor::getFieldStructValuePointer(omnetpp::any_ptr object, int field, int i) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount())
            return base->getFieldStructValuePointer(object, field, i);
        field -= base->getFieldCount();
    }
    DirectedRoutingHeader *pp = omnetpp::fromAnyPtr<DirectedRoutingHeader>(object); (void)pp;
    switch (field) {
        default: return omnetpp::any_ptr(nullptr);
    }
}

void DirectedRoutingHeaderDescriptor::setFieldStructValuePointer(omnetpp::any_ptr object, int field, int i, omnetpp::any_ptr ptr) const
{
    omnetpp::cClassDescriptor *base = getBaseClassDescriptor();
    if (base) {
        if (field < base->getFieldCount()){
            base->setFieldStructValuePointer(object, field, i, ptr);
            return;
        }
        field -= base->getFieldCount();
    }
    DirectedRoutingHeader *pp = omnetpp::fromAnyPtr<DirectedRoutingHeader>(object); (void)pp;
    switch (field) {
        default: throw omnetpp::cRuntimeError("Cannot set field %d of class 'DirectedRoutingHeader'", field);
    }
}

}  // namespace directed
}  // namespace routing
}  // namespace flora

namespace omnetpp {

}  // namespace omnetpp

