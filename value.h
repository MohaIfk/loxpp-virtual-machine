#pragma once
#ifndef LOX_VALUE
#define LOX_VALUE 1
#include <cassert>
#include <cstring>
#include <cstdint>
#include <type_traits>
#include "common.h"
#include "obj.h"

#if defined(__GNUC__) || defined(__clang__)
#define FORCE_INLINE inline
// __attribute__((always_inline))
#else
#define FORCE_INLINE inline
#endif


struct lox_value {
  /**
   * ASCII representation of the 64-bit meta field,
   * from the most significant bit (MSB) to the least significant bit (LSB).
   * Bit: 63                                  8 7     4 3     0
   *      +-----------------------------------+-------+-------+
   *      |              FLAGS (56 bits)      |  LEN  |  TAG  |
   *      +-----------------------------------+-------+-------+
   * Bits 0-3 (4 bits): TAG (e.g., t_int, t_double, t_str)
   * Bits 4-7 (4 bits): LEN (Used for inline strings)
   * Bits 8-63 (56 bits): FLAGS (Bit 8 is flag_gc_mark)
   */
  uint64_t meta;
  uint64_t payload; // raw: int64, double bits, ptr, up to 8 inline bytes
  /*
   * In the right environment and conditions I expect lox_value to be:
   * Size: 16 bytes
   * Alignment: 8 bytes
   * I will add a static_assert somewhere (added at the end of this file)
   */

  // Layout constants
  static constexpr unsigned tag_bits = 4;
  static constexpr unsigned len_bits = 4; // supports 0..15 we use 0..8
  static constexpr unsigned tag_shift = 0;
  static constexpr unsigned len_shift = tag_shift + tag_bits;
  static constexpr uint64_t tag_mask = (1ull << tag_bits) - 1ull;
  static constexpr uint64_t len_mask = ((1ull << len_bits) - 1ull) << len_shift;

  // Frame mask convering tag+len only (used in equality)
  static constexpr uint64_t meta_content_mask = ((1ull << (tag_bits + len_bits)) - 1ull);

  // Flag start at bit (tag_bits + len_bits)
  static constexpr unsigned flags_shift = tag_bits + len_bits;
  static constexpr uint64_t flag_gc_mark = (1ull << flags_shift); // i don't know if Robert will add a GC later in his book, so I reserve it early
  // my future me to add any new flag: (uint64_t)(1ull << (flags_shift + n))
  // maybe we can add the type of what we are pointing too (like instead of pointing on a general struct that will direct us later we store the info here in the main one <reduce operation and space and it's more short to implement>)

  // Types
  static constexpr uint64_t t_int = 0x0;
  static constexpr uint64_t t_double = 0x1;
  static constexpr uint64_t t_bool = 0x2;
  static constexpr uint64_t t_nil = 0x3;
  static constexpr uint64_t t_obj = 0x4; // pointer to heap object TODO: implement basic object for string and array objects
  static constexpr uint64_t t_str_inline = 0x5; // inline 1..8 bytes (if the string is 8 bytes long or less we store it derictly in the payload for fast operation
  static constexpr uint64_t t_undef = 0xF; // Undefined/Error state
  // we have 4 bits for tag which means 16 different types we used 7 we can implement others if we need but i think we will only need those :>

  // Helper to build meta field
  FORCE_INLINE static uint64_t make_meta_taglen(uint64_t tag, uint64_t len = 0) {
    return ((len << len_shift) & len_mask) | ((tag << tag_shift) & tag_mask);
  }

  // Factories
  FORCE_INLINE static lox_value makeInt(int64_t x) {
    lox_value v{};
    v.meta = make_meta_taglen(t_int, 0);
    v.payload = static_cast<uint64_t>(x);
    return v;
  }

  FORCE_INLINE static lox_value makeDouble(double d) {
    lox_value v{};
    v.meta = make_meta_taglen(t_double, 0);
    uint64_t bits;
    static_assert(sizeof(double) == sizeof(uint64_t));
    std::memcpy(&bits, &d, sizeof(bits));
    v.payload = bits;
    return v;
  }

  FORCE_INLINE static lox_value makeBool(bool b) {
    lox_value v{};
    v.meta = make_meta_taglen(t_bool, 0);
    v.payload = b ? 1ull : 0ull;
    return v;
  }

  FORCE_INLINE static lox_value makeNil() {
    lox_value v{};
    v.meta = make_meta_taglen(t_nil, 0);
    v.payload = 0;
    return v;
  }

  FORCE_INLINE static lox_value makeUndef() {
    lox_value v{};
    v.meta = make_meta_taglen(t_undef, 0);
    v.payload = 0;
    return v;
  }

  FORCE_INLINE static lox_value Undefined() {
    // This will be optimized to a constant
    return makeUndef();
  }

  // Oh no template!
  template <typename T> requires std::is_pointer_v<T*>
  FORCE_INLINE static lox_value makeObj(T* ptr) {
    // redundancy but won't hurt XD
    static_assert(std::is_pointer_v<T*>, "makeObj expects pointer type");
    lox_value v{};
    v.meta = make_meta_taglen(t_obj, 0);
    // I think I am playing with fire (single bit flip, and we will use payload as ptr!)
    v.payload = reinterpret_cast<uint64_t>(ptr);
    return v;
  }

  FORCE_INLINE static lox_value makeStr(const char* bytes, const uint8_t len) {
    assert(len <= 8); // allow len == 0 for empty string
    // nullptr is not allowed in bytes, the behavior of memcpy(&tmp, nullptr, 0ull); is not well-defined
    // I won't add checks for that and i will make it the called responsibility
    lox_value v{};
    v.meta = make_meta_taglen(t_str_inline, len);
    // zero payload then copy len bytes
    uint64_t tmp = 0;
    std::memcpy(&tmp, bytes, len);
    v.payload = tmp;
    return v;
  }

  // Accessors
  [[nodiscard]] FORCE_INLINE uint64_t tag() const { return meta & tag_mask; }
  [[nodiscard]] FORCE_INLINE uint8_t len() const { return static_cast<uint8_t>((meta & len_mask) >> len_shift); }

  [[nodiscard]] FORCE_INLINE bool isInt() const { return tag() == t_int; }
  [[nodiscard]] FORCE_INLINE bool isDouble() const { return tag() == t_double; }
  [[nodiscard]] FORCE_INLINE bool isNumber() const { return tag() == t_int || tag() == t_double; }
  [[nodiscard]] FORCE_INLINE bool isBool() const { return tag() == t_bool; }
  [[nodiscard]] FORCE_INLINE bool isNil() const { return tag() == t_nil; }
  [[nodiscard]] FORCE_INLINE bool isObj() const { return tag() == t_obj; }
  [[nodiscard]] FORCE_INLINE bool isStr() const { return tag() == t_str_inline; }
  [[nodiscard]] FORCE_INLINE bool isUndef() const { return tag() == t_undef; }
  // I think that isStr may be confusing in the future (how to know if it's a ptr to a string struct or an embedded str) in high level implementation you don't want to see that it's confusing :<

  // We need to check to type first
  [[nodiscard]] FORCE_INLINE int64_t asInt() const { return static_cast<int64_t>(payload); }
  [[nodiscard]] FORCE_INLINE double asDouble() const {
    double d;
    // compilers optimize this to MOV (I hope so :>)
    std::memcpy(&d, &payload, sizeof(d));
    return d;
  }
  [[nodiscard]] FORCE_INLINE double asNumber() const {
    return isInt() ? static_cast<double>(asInt()) : asDouble();
  }
  [[nodiscard]] FORCE_INLINE bool asBool() const { return (payload & 1ull) != 0; }
  // Oh no, another template
  template<typename T> requires std::is_pointer_v<T*>
  [[nodiscard]] FORCE_INLINE T* asObj() const {
    return reinterpret_cast<T*>(static_cast<uintptr_t>(payload));
  }
  [[nodiscard]] FORCE_INLINE uint8_t asStr(char out[8]) const {
    const uint8_t l = len();
    assert(l >= 1 && l <= 8);
    std::memcpy(out, &payload, l); // copy exactly l bytes;
    return l;
  }

  // Central Behavior Logic

  /**
   * @brief Defines Lox's "truthiness".
   * In Lox, only 'nil' and 'false' are falsy. Everything else is truthy.
   */
  [[nodiscard]] FORCE_INLINE bool isFalsy() const {
    return isNil() || (isBool() && asBool() == false);
  }

  // Operator Overloads

  /**
   * @brief Logical NOT operator.
   * Returns a lox_value (Bool) based on truthiness.
   */
  FORCE_INLINE lox_value operator!() const {
    return makeBool(isFalsy());
  }

  /**
   * @brief Unary negation operator.
   * Only valid for numbers. Returns Undefined otherwise.
   */
  FORCE_INLINE lox_value operator-() const {
    if (isInt()) {
      return makeInt(-asInt());
    }
    if (isDouble()) {
      return makeDouble(-asDouble());
    }
    return Undefined();
  }

  /**
   * @brief Addition operator.
   * NOTE: This only handles NUMERIC addition.
   * The VM must handle string concatenation as it requires allocation.
   */
  FORCE_INLINE lox_value operator+(const lox_value& o) const {
    switch (tag()) {
      case t_int: {
        if (o.isInt()) {
          return makeInt(asInt() + o.asInt()); // int + int
        }
        if (o.isDouble()) {
          return makeDouble(asNumber() + o.asNumber()); // int + double
        }
        return Undefined();
      }
      case t_double: {
        if (o.isNumber()) {
          return makeDouble(asNumber() + o.asNumber()); // double + double
        }
        return Undefined();
      }
      case t_obj: {
        switch (asObj<lox_obj>()->type) {
          case ObjType::STRING: {
            if (o.isStr()) {
              const auto str = asObj<lox_obj_string>();
              return makeObj(lox_obj_string::concatenate(str->chars, str->len, std::bit_cast<char *>(&o.payload), o.len()));
            }
            if (!o.isObj()) return Undefined();
            if (o.asObj<lox_obj>()->type == ObjType::STRING) {
              return makeObj(*asObj<lox_obj_string>() + *o.asObj<lox_obj_string>());
            }
            break;
          }
          default: return Undefined();
        }
        break;
      }
      case t_str_inline: {
        switch (o.tag()) {
          case t_str_inline: {
            const size_t t_len = len() + o.len();
            if (t_len > 8) {
              return makeObj(lox_obj_string::concatenate(std::bit_cast<char *>(&payload), len(), std::bit_cast<char *>(&o.payload), o.len()));
            }
            lox_value v{};
            v.meta = make_meta_taglen(t_str_inline, t_len);
            uint64_t tmp = 0;
            std::memcpy(&tmp, &payload, len());
            std::memcpy(std::bit_cast<char*>(&tmp) + len(), &o.payload, o.len());
            v.payload = tmp;
            return v;
          }
          case t_obj: {
            switch (o.asObj<lox_obj>()->type) {
              case ObjType::STRING: {
                const auto str = o.asObj<lox_obj_string>();
                return makeObj(lox_obj_string::concatenate(std::bit_cast<char *>(&payload), len(), str->chars, str->len));
              }
              default: return Undefined();
            }
          }
          default: return Undefined();
        }
      }
      default: return Undefined();
    }
    return Undefined();
  }

  /**
   * @brief Subtraction operator. Numeric only.
   */
  FORCE_INLINE lox_value operator-(const lox_value& o) const {
    if (isInt() && o.isInt()) {
      return makeInt(asInt() - o.asInt());
    }
    if (isNumber() && o.isNumber()) {
      return makeDouble(asNumber() - o.asNumber());
    }
    return Undefined();
  }

  /**
   * @brief Multiplication operator. Numeric only.
   */
  FORCE_INLINE lox_value operator*(const lox_value& o) const {
    if (isInt() && o.isInt()) {
      return makeInt(asInt() * o.asInt());
    }
    if (isNumber() && o.isNumber()) {
      return makeDouble(asNumber() * o.asNumber());
    }
    return Undefined();
  }

  /**
   * @brief Division operator. Numeric only.
   * Note: Lox numeric division always produces a double.
   */
  FORCE_INLINE lox_value operator/(const lox_value& o) const {
    if (isNumber() && o.isNumber()) {
      // Per Lox spec, division always results in a float
      return makeDouble(asNumber() / o.asNumber());
    }
    return Undefined();
  }

  // Comparison Operators

  /**
     * @brief Equality operator (The 'equals' function previously)
     * Handles numeric promotion (int == double) and correct double comparison.
     */
  FORCE_INLINE bool operator==(const lox_value& o) const {
    if (isNumber()) {
      if (o.isNumber()) {
        // Numeric-to-Numeric: Handles int/double promotion
        // and IEEE 754 rules (NaN != NaN, +0.0 == -0.0)
        return asNumber() == o.asNumber();
      }
      return false; // Number != Non-Number
    }
    if (o.isNumber()) {
      return false; // Non-Number != Number
    }

    // At this point, neither is numeric.
    // Bitwise comparison is correct for nil, bool, obj, and inline-str.
    uint64_t a_meta = meta & meta_content_mask;
    uint64_t b_meta = o.meta & meta_content_mask;
    return (a_meta == b_meta) & (payload == o.payload);
  }

  FORCE_INLINE bool operator!=(const lox_value& o) const {
    return !(*this == o);
  }

  /**
   * @brief Less-than operator. Numeric only.
   */
  FORCE_INLINE lox_value operator<(const lox_value& o) const {
    if (isNumber() && o.isNumber()) {
      return makeBool(asNumber() < o.asNumber());
    }
    return Undefined();
  }

  /**
   * @brief Greater-than operator. Numeric only.
   */
  FORCE_INLINE lox_value operator>(const lox_value& o) const {
    if (isNumber() && o.isNumber()) {
      return makeBool(asNumber() > o.asNumber());
    }
    return Undefined();
  }

  FORCE_INLINE lox_value operator<=(const lox_value& o) const {
    if (isNumber() && o.isNumber()) {
      return makeBool(asNumber() <= o.asNumber());
    }
    return Undefined();
  }

  FORCE_INLINE lox_value operator>=(const lox_value& o) const {
    if (isNumber() && o.isNumber()) {
      return makeBool(asNumber() >= o.asNumber());
    }
    return Undefined();
  }

  // fast hash (simple, fast mixer)
  [[nodiscard]] FORCE_INLINE uint64_t fastHash() const {
    uint64_t a = (meta & meta_content_mask) + 0x9e3779b97f4a7c15ull;
    uint64_t b = payload;
    a ^= (b >> 33) + (b << 11);
    b ^= (a >> 29) + (a << 7);
    /*
     * if we want a final avalanche
     * we can use MurmurHash3 finilizer style:
     * uint64_t h = a ^ b;
     * h ^= h >> 33;
     * h *= 0xff51afd7ed558ccdull;
     * h ^= h >> 33;
     * return h;
     * but this adds 4 more operations for marginal benefit,
     * i think the original is the better trade-off :>
     */
    return a ^ b;
  }

  // GC helpers (operate only on flag bit)
  // I don't think toggling GC flags at equality-critical times is a good idea,
  // flags are masked out in equals but set/clearing them still writes meta
  // and can cause store-store hazards if done concurrently.
  FORCE_INLINE void setGCMark() { meta |= flag_gc_mark; }
  FORCE_INLINE void clearGCMark() { meta &= ~flag_gc_mark; }
  [[nodiscard]] FORCE_INLINE bool isGCMark() const { return (meta & flag_gc_mark) != 0; }

  FORCE_INLINE void printValue() const {
    switch(tag()) {
      case t_int:
        std::cout << asInt(); break;
      case t_double:
        std::cout << asDouble(); break;
      case t_bool:
        std::cout << (asBool() ? "true" : "false"); break;
      case t_nil:
        std::cout << "nil"; break;
      case t_obj:
        std::cout << "object"; break;
      case t_str_inline:
        char buffer[8];
        if (const uint8_t len = asStr(buffer); len == 0) {
          std::cout << "\"\"";
        } else {
          std::cout << std::string_view(buffer, len);
        }
        break;
      case t_undef:
        std::cout << "undefined"; break;
      default:
        std::cout << "unknown"; break;
    }
  }

  [[nodiscard]] FORCE_INLINE std::string getValueAsString() const {
    switch(tag()) {
      case t_int:
        return std::to_string(asInt());
      case t_double:
        return std::to_string(asDouble());
      case t_bool:
        return asBool() ? "true" : "false";
      case t_nil:
        return "nil";
      case t_obj:
        {
        auto a = *asObj<lox_obj>();
          switch (a.type) {
            case ObjType::STRING:
              return std::string(asObj<lox_obj_string>()->view());
            default: return "object";
          }
        }
      case t_str_inline:
        char buffer[8];
        if (const uint8_t len = asStr(buffer); len == 0) {
          return "\"\"";
        } else {
          return {buffer, len};
        }
        break;
      case t_undef:
        return "undefined";
      default:
        return "unknown";
    }
  }

  [[nodiscard]] FORCE_INLINE std::string getTypeAsString() const {
    switch(tag()) {
      case t_int:
        return "int";
      case t_double:
        return "double";
      case t_bool:
        return "bool";
      case t_nil:
        return "nil";
      case t_obj:
        {
        auto a = *asObj<lox_obj>();
          switch (a.type) {
            case ObjType::STRING:
              return "object: string";
            default: return "object: unknown";
          }
        }
      case t_str_inline:
        return "inline string";
      case t_undef:
        return "undefined";
      default:
        return "unknown";
    }
  }

  [[nodiscard]] FORCE_INLINE size_t getSize() const {
    constexpr size_t size = sizeof(lox_value);
    if (isObj()) {
      switch (asObj<lox_obj>()->type) {
        case ObjType::STRING:
          return size + asObj<lox_obj_string>()->size();
        default: return size; // Unknown obj
      }
    }
    return size;
  }
};

// Safety checks
static_assert(sizeof(uint64_t) == 8, "Expect 64-bit integer uint64_t"); // maybe we are on a 32-bit machine
static_assert(sizeof(lox_value) == 16, "sizeof lox_value must be 16-bytes");
static_assert(alignof(lox_value) == 8, "alignof lox_value must be 8-bytes");
#endif // LOX_VALUE