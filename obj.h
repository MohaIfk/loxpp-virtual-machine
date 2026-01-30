#pragma once
#ifndef LOX_OBJ
#define LOX_OBJ 1

#if defined(__GNUC__) || defined(__clang__)
#define FORCE_INLINE inline __attribute__((always_inline))
#else
#define FORCE_INLINE inline
#endif
#include <algorithm>

/**
 * @enum ObjType
 * Represents the various types of objects within the system.
 *
 * @var ObjType::STRING
 * Represents a string object.
 *
 * @var ObjType::FUNCTION
 * Represents a function object.
 *
 * @var ObjType::NATIVE
 * Represents a native function object.
 *
 * @var ObjType::CLOSURE
 * Represents a closure object.
 *
 * @var ObjType::UPVALUE
 * Represents an upvalue object, typically used for closed-over variables in closures.
 *
 * @var ObjType::CLASS
 * Represents a class object.
 *
 * @var ObjType::INSTANCE
 * Represents an instance object, which is an instantiation of a class.
 */
enum class ObjType : uint8_t {
  STRING = 0,
  FUNCTION = 1,
  NATIVE = 2,
  CLOSURE = 3,
  UPVALUE = 4,
  CLASS = 5,
  INSTANCE = 6,
  ARRAY = 7
};

struct lox_obj {
  ObjType type; /**
   * Represents the type of an object within the system. The ObjType enumeration defines
   * different categories of objects such as strings, functions, and classes. This variable
   * is used to determine the object's type dynamically at runtime.
   */
  bool is_marked;
  lox_obj* next;      // For GC linked list

  explicit lox_obj(ObjType type, lox_obj* next) : type(type), is_marked(false), next(next) {}

  [[nodiscard]] FORCE_INLINE bool isString() const { return type == ObjType::STRING; }
  /**
   * Checks if the given input is a function.
   *
   * This method evaluates whether the provided input is of the
   * function type or not. It is useful for performing type checks
   * before invoking or handling a function.
   *
   * @return True if the input is a function, otherwise false.
   */
  [[nodiscard]] FORCE_INLINE bool isFunction() const { return type == ObjType::FUNCTION; }
  [[nodiscard]] FORCE_INLINE bool isNative() const { return type == ObjType::NATIVE; }
  [[nodiscard]] FORCE_INLINE bool isClosure() const { return type == ObjType::CLOSURE; }
  [[nodiscard]] FORCE_INLINE bool isUpvalue() const { return type == ObjType::UPVALUE; }
  /**
   * Checks if the given object is a class type.
   *
   * This method determines if the argument passed is classified as a class type
   * in the context it is being evaluated.
   *
   * @return True if the object is a class type, otherwise false.
   */
  [[nodiscard]] FORCE_INLINE bool isClass() const { return type == ObjType::CLASS; }
  /**
   * Checks whether the object is of type `INSTANCE`.
   *
   * @return True if the object type is `INSTANCE`, otherwise false.
   */
  [[nodiscard]] FORCE_INLINE bool isInstance() const { return type == ObjType::INSTANCE; }
  [[nodiscard]] FORCE_INLINE bool isArray() const { return type == ObjType::ARRAY; }

  FORCE_INLINE void setGCMark() { is_marked = true; }

  FORCE_INLINE void clearGCMark() { is_marked = false; }
  [[nodiscard]] FORCE_INLINE bool isGCMark() const { return is_marked; }
};

inline lox_obj* objsHead = nullptr;

/**
 * @struct lox_obj_string
 * @brief Represents an object string in the Lox language interpreter.
 *
 * This structure handles UTF-8 encoded strings with various utilities
 * such as hashing, UTF-8 character counting, and string allocation,
 * while integrating with the Lox object system.
 */
struct lox_obj_string {
  lox_obj obj;
  size_t len;
  size_t char_len; // number of UTF-8 code points
  uint32_t hash;
  /**
   * @brief Represents a collection of characters or symbols.
   *
   * The `chars` class is designed to handle character data, allowing for
   * storage and manipulation of textual information. This class provides
   * functionality to manage characters or symbols as a unit, enabling
   * tasks such as appending, removing, or analyzing individual elements.
   * It may also provide various utility methods for working with text-like data.
   *
   * Users can leverage this class in scenarios involving text processing,
   * string manipulation, or managing custom character sets.
   */
  char chars[];

  static constexpr uint32_t FNV_OFFSET = 2166136261u;
  static constexpr uint32_t FNV_PRIME  = 16777619u;

  /**
   * @brief Computes the FNV-1a hash for a given string.
   *
   * This function implements the Fowler-Noll-Vo (FNV-1a) hashing algorithm to calculate
   * a 32-bit hash value for the input string. It is widely used for hash table
   * computations due to its simplicity and effectiveness in producing low collision rates.
   *
   * @param key The input string to be hashed.
   * @param len The length of the input string in bytes.
   * @return uint32_t The computed hash value for the input string.
   */
  static uint32_t hash_string(const char* key, const size_t len) {
    uint32_t hash = FNV_OFFSET;
    for (size_t i = 0; i < len; i++) {
      hash ^= static_cast<uint8_t>(key[i]);
      hash *= FNV_PRIME;
    }
    return hash;
  }

  /**
   * @brief Counts the number of UTF-8 encoded characters in a given string.
   *
   * This function calculates the total count of UTF-8 characters in the
   * input string, where the string is assumed to be encoded in UTF-8 format.
   * It iterates through the string byte by byte and correctly identifies
   * the leading bytes of UTF-8 characters to determine the character count.
   *
   * @param s The input string to be analyzed. It is expected to be a valid UTF-8 encoded string.
   * @param byte_len The input length.
   * @return size_t The total number of UTF-8 characters in the input string.
   *
   * @throws std::invalid_argument If the input string is not a valid UTF-8 encoded string.
   */
  static size_t count_utf8_chars(const char* s, size_t byte_len) {
    size_t char_count = 0;
    for (size_t i = 0; i < byte_len && s[i]; ++char_count) {
      auto b = static_cast<unsigned char>(s[i]);
      if (b < 0x80) i += 1;
      else if ((b >> 5) == 0b110 && i + 1 < byte_len) i += 2;
      else if ((b >> 4) == 0b1110 && i + 2 < byte_len) i += 3;
      else if ((b >> 3) == 0b11110 && i + 3 < byte_len) i += 4;
      else i++;
    }
    return char_count;
  }

  /**
   * @brief Allocates and initializes a `lox_obj_string` object.
   *
   * This function creates a new `lox_obj_string` object, which represents
   * a string in the system. It allocates the required memory for the string,
   * initializes its fields, calculates its hash value, and determines the
   * number of UTF-8 characters. The string content is copied from the provided
   * source buffer, if any.
   *
   * @param src The source string to be copied into the new `lox_obj_string`.
   *            Can be `nullptr` if `len` is 0.
   * @param len The size of the source string in bytes. Must match the actual size
   *            if `src` is non-null.
   * @return lox_obj_string* A pointer to the allocated and initialized string object.
   *
   * @throws std::invalid_argument If `src` is `nullptr` but `len` is non-zero.
   * @throws std::bad_alloc If memory allocation fails.
   */
  static lox_obj_string* allocate_string(const char* src, const size_t len) {
    if (src == nullptr && len != 0) throw std::invalid_argument("src is null but len != 0");

    size_t total_size = sizeof(lox_obj_string) + len + 1; // +1 for null terminator
    void* ptr = std::malloc(total_size);
    if (ptr == nullptr) {
      throw std::bad_alloc();
    }

    auto* result = static_cast<lox_obj_string*>(ptr);

    // Initialize the object header
    new(&result->obj) lox_obj(ObjType::STRING, objsHead);
    objsHead = reinterpret_cast<lox_obj*>(result);

    // Initialize string data
    result->len = len;
    if (len > 0) {
      std::memcpy(result->chars, src, len);
    }
    result->chars[len] = 0;

    // Calculate hash
    result->hash = hash_string(result->chars, len);
    // Calculate the char count
    result->char_len = count_utf8_chars(result->chars, len);

    return result;
  }

  /**
   * @brief Frees memory allocated for a lox_obj_string object.
   *
   * This function releases the memory occupied by a `lox_obj_string` object.
   *
   * @param obj A pointer to the object to be freed. The provided object is expected to be
   *            of type `lox_obj_string`. Passing other object types or invalid pointers
   *            may result in undefined behavior.
   */
  static void free_string(void* obj) noexcept(true) {
    auto* s = static_cast<lox_obj_string*>(obj);
    std::cout << "Freeing: bytes: " << s->len << " codepoints: " << s->char_len << std::endl;
    std::free(obj);
  }

  [[nodiscard]] FORCE_INLINE std::string_view view() const {
    return {chars, len};
  }

  [[nodiscard]] FORCE_INLINE const char* c_str() const {
    return chars;
  }

  [[nodiscard]] FORCE_INLINE size_t size() const {
    return sizeof(lox_obj_string) + sizeof(char) * (len + 1);
  }

  // Determine length in bytes of a UTF-8 sequence given its first byte.
  static FORCE_INLINE size_t utf8_first_byte_len(unsigned char b) noexcept {
    if ((b & 0x80) == 0x00) return 1;
    if ((b & 0xE0) == 0xC0) return 2;
    if ((b & 0xF0) == 0xE0) return 3;
    if ((b & 0xF8) == 0xF0) return 4;
    // malformed leading byte: treat as single byte to avoid infinite loops
    return 1;
  }

  /**
   * @brief Retrieves a UTF-8 encoded character at the specified index.
   *
   * This function locates a character in a UTF-8 encoded string based on its
   * character index. It accounts for variable-length encoding of UTF-8 and returns
   * a view of the specified character. If the index is out of range, an exception
   * is thrown.
   *
   * @param index The zero-based index of the desired UTF-8 character.
   * @return std::string_view A view of the UTF-8 character at the specified index.
   *
   * @throws std::out_of_range If the provided index is outside the range of available characters.
   */
  [[nodiscard]] std::string_view utf8_at(size_t index) const {
    size_t byte_pos = 0;
    size_t char_pos = 0;

    while (byte_pos < len && char_pos < index) {
      auto b = static_cast<unsigned char>(chars[byte_pos]);
      if (b < 0x80) byte_pos += 1;
      else if (b < 0xE0) byte_pos += 2;
      else if (b < 0xF0) byte_pos += 3;
      else byte_pos += 4;
      ++char_pos;
    }

    if (byte_pos >= len) {
      throw std::out_of_range("utf8_at(): index out of range");
    }

    // Determine UTF-8 sequence length for this character
    auto b = static_cast<unsigned char>(chars[byte_pos]);
    size_t char_size;
    if (b < 0x80) char_size = 1;
    else if (b < 0xE0) char_size = 2;
    else if (b < 0xF0) char_size = 3;
    else char_size = 4;
    return {chars + byte_pos, char_size};
  }

  // Return a std::string_view representing codepoint-range [start, start+count)
  // If count == npos, it extends to the end.
  [[nodiscard]] std::string_view utf8_substr_view(size_t start, size_t count = std::string::npos) const {
    if (start >= char_len) return {};

    // find start byte pos
    size_t byte_pos = 0, char_pos = 0;
    while (byte_pos < len && char_pos < start) {
      size_t sz = utf8_first_byte_len(static_cast<unsigned char>(chars[byte_pos]));
      if (byte_pos + sz > len) { byte_pos = len; break; }
      byte_pos += sz;
      ++char_pos;
    }
    if (byte_pos >= len) return {};

    // if count is npos, slice to end
    if (count == std::string::npos) {
      return {chars + byte_pos, len - byte_pos};
    }

    // find end byte pos
    size_t end_byte = byte_pos;
    size_t remaining = count;
    while (end_byte < len && remaining > 0) {
      size_t sz = utf8_first_byte_len(static_cast<unsigned char>(chars[end_byte]));
      if (end_byte + sz > len) { end_byte = len; break; }
      end_byte += sz;
      --remaining;
    }
    return {chars + byte_pos, end_byte - byte_pos};
  }

  FORCE_INLINE lox_obj_string* operator+(const lox_obj_string& o) const {
    return concatenate(chars, len, o.chars, o.len);
  }

  static FORCE_INLINE lox_obj_string* concatenate(const char* c, size_t len, const char* o_c, size_t o_len) {
    size_t n_len = len + o_len;
    size_t n_total_size = sizeof(lox_obj_string) + n_len + 1;
    void* ptr = std::malloc(n_total_size);
    if (ptr == nullptr) {
      return nullptr;
    }
    auto* result = static_cast<lox_obj_string*>(ptr);
    new(&result->obj) lox_obj(ObjType::STRING, objsHead);
    objsHead = reinterpret_cast<lox_obj*>(result);

    result->len = n_len;
    std::memcpy(result->chars, c, len);
    std::memcpy(result->chars + len, o_c, o_len);
    result->chars[n_len] = 0;
    result->hash = hash_string(result->chars, n_len);
    result->char_len = count_utf8_chars(result->chars, n_len);
    return result;
  }

  FORCE_INLINE char operator[](size_t i) const {
    return chars[i];
  }

  FORCE_INLINE bool operator==(const lox_obj_string& o) const {
    return len == o.len && memcmp(chars, o.chars, len) == 0;
  }

  [[nodiscard]] bool starts_with(const lox_obj_string& prefix) const noexcept {
    if (len < prefix.len) return false;
    return memcmp(chars, prefix.chars, prefix.len) == 0;
  }

  [[nodiscard]] bool ends_with(const lox_obj_string& suffix) const noexcept {
    if (len < suffix.len) return false;
    return memcmp(chars + (len - suffix.len), suffix.chars, suffix.len) == 0;
  }

  [[nodiscard]] bool contains(const lox_obj_string& needle) const noexcept {
    if (needle.len == 0) return false;
    if (len < needle.len) return false;
    return std::search(chars, chars + len, needle.chars, needle.chars + needle.len) != chars + len;
  }
};

#undef FORCE_INLINE
#endif
