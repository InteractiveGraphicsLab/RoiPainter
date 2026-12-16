#pragma once

#include <cmath>
#include <fstream>
#include <limits>
#include <locale>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace blender_attachment
{
struct SurfacePoint
{
  std::string object;
  std::string source_obj;
  int vertices[3] = {};
  double weights[3] = {};
  double obj_coordinate[3] = {};
  double vertex_coordinates[3][3] = {};
};

struct Pair
{
  std::string id, relation;
  SurfacePoint source, target;
  bool is_direct_bone = false;
  bool is_continuity = false;
};

namespace detail
{
// This reader recognizes only the JSON vocabulary needed by the Blender exporter.
// The small JSON representation also lets newer exporters add metadata safely.
struct JsonValue
{
  enum class Kind { Null, Boolean, Number, String, Array, Object };
  Kind kind = Kind::Null;
  bool boolean = false;
  double number = 0;
  std::string text;
  std::vector<JsonValue> list;
  std::map<std::string, JsonValue> fields;
};

class JsonReader
{
public:
  explicit JsonReader(const std::string& text) : m_text(text) {}

  JsonValue Read()
  {
    // Accommodate an optional UTF-8 BOM.
    if (m_text.compare(0, 3, "\xEF\xBB\xBF") == 0) m_pos = 3;
    JsonValue value = ReadValue(0);
    SkipWhitespace();
    if (m_pos != m_text.size()) Fail("Unexpected trailing data");
    return value;
  }

private:
  const std::string& m_text;
  size_t m_pos = 0;

  char Peek() const { return m_pos < m_text.size() ? m_text[m_pos] : '\0'; }

  void SkipWhitespace()
  {
    while (Peek() == ' ' || Peek() == '\t' || Peek() == '\r' || Peek() == '\n') ++m_pos;
  }

  bool Consume(char expected)
  {
    if (m_pos >= m_text.size() || Peek() != expected) return false;
    ++m_pos;
    return true;
  }

  void Expect(char expected)
  {
    if (!Consume(expected)) Fail(std::string("Expected '") + expected + "'");
  }

  void ExpectLiteral(const char* literal, size_t size)
  {
    if (m_text.compare(m_pos, size, literal) != 0) Fail("Invalid JSON value");
    m_pos += size;
  }

  [[noreturn]] void Fail(const std::string& message) const
  {
    throw std::runtime_error(message + " at byte " + std::to_string(m_pos + 1));
  }

  JsonValue ReadValue(int depth)
  {
    if (depth > 64) Fail("JSON nesting is too deep");
    SkipWhitespace();
    JsonValue value;
    switch (Peek())
    {
      case '{':
      {
        value.kind = JsonValue::Kind::Object;
        ++m_pos;
        SkipWhitespace();
        if (Consume('}')) break;
        do
        {
          SkipWhitespace();
          std::string key = ReadString();
          SkipWhitespace();
          Expect(':');
          if (!value.fields.emplace(std::move(key), ReadValue(depth + 1)).second)
            Fail("Duplicate JSON field");
          SkipWhitespace();
        } while (Consume(','));
        Expect('}');
        break;
      }
      case '[':
        value.kind = JsonValue::Kind::Array;
        ++m_pos;
        SkipWhitespace();
        if (Consume(']')) break;
        do
        {
          value.list.push_back(ReadValue(depth + 1));
          SkipWhitespace();
        } while (Consume(','));
        Expect(']');
        break;
      case '"':
        value.kind = JsonValue::Kind::String;
        value.text = ReadString();
        break;
      case 't':
        ExpectLiteral("true", 4);
        value.kind = JsonValue::Kind::Boolean;
        value.boolean = true;
        break;
      case 'f':
        ExpectLiteral("false", 5);
        value.kind = JsonValue::Kind::Boolean;
        break;
      case 'n':
        ExpectLiteral("null", 4);
        break;
      default:
        value.kind = JsonValue::Kind::Number;
        value.number = ReadNumber();
    }
    return value;
  }

  static bool IsDigit(char c) { return c >= '0' && c <= '9'; }

  void RequireDigits()
  {
    if (!IsDigit(Peek())) Fail("Expected digits");
    while (IsDigit(Peek())) ++m_pos;
  }

  double ReadNumber()
  {
    const size_t start = m_pos;
    Consume('-');
    if (!Consume('0')) RequireDigits();
    if (Consume('.')) RequireDigits();
    if (Consume('e') || Consume('E'))
    {
      if (!Consume('+')) Consume('-');
      RequireDigits();
    }
    std::istringstream input(m_text.substr(start, m_pos - start));
    input.imbue(std::locale::classic());
    double number = 0;
    if (!(input >> number) || !std::isfinite(number)) Fail("Invalid or unrepresentable number");
    return number;
  }

  unsigned ReadHexCode()
  {
    unsigned code = 0;
    for (int i = 0; i < 4; ++i)
    {
      const char c = Peek();
      code *= 16;
      if (c >= '0' && c <= '9') code += c - '0';
      else if (c >= 'a' && c <= 'f') code += c - 'a' + 10;
      else if (c >= 'A' && c <= 'F') code += c - 'A' + 10;
      else Fail("Invalid Unicode escape");
      ++m_pos;
    }
    return code;
  }

  static void AppendUtf8(std::string& value, unsigned code)
  {
    if (code < 0x80)
    {
      value.push_back(static_cast<char>(code));
      return;
    }
    const int continuation_count = code < 0x800 ? 1 : (code < 0x10000 ? 2 : 3);
    const unsigned prefix[] = {0, 0xc0, 0xe0, 0xf0};
    value.push_back(static_cast<char>(prefix[continuation_count] | (code >> (6 * continuation_count))));
    for (int i = continuation_count - 1; i >= 0; --i)
      value.push_back(static_cast<char>(0x80 | ((code >> (6 * i)) & 0x3f)));
  }

  void ReadEscapedUnicode(std::string& value)
  {
    unsigned code = ReadHexCode();
    if (code >= 0xd800 && code <= 0xdbff)
    {
      Expect('\\');
      Expect('u');
      const unsigned low = ReadHexCode();
      if (low < 0xdc00 || low > 0xdfff) Fail("Invalid Unicode surrogate pair");
      code = 0x10000 + ((code - 0xd800) << 10) + (low - 0xdc00);
    }
    else if (code >= 0xdc00 && code <= 0xdfff)
      Fail("Unexpected low Unicode surrogate");
    AppendUtf8(value, code);
  }

  void ReadUtf8Bytes(std::string& value, unsigned char first)
  {
    const size_t start = m_pos - 1;
    int remaining = 0;
    unsigned code = 0, minimum = 0;
    if (first >= 0xc2 && first <= 0xdf) { remaining = 1; code = first & 0x1f; minimum = 0x80; }
    else if (first >= 0xe0 && first <= 0xef) { remaining = 2; code = first & 0x0f; minimum = 0x800; }
    else if (first >= 0xf0 && first <= 0xf4) { remaining = 3; code = first & 0x07; minimum = 0x10000; }
    else Fail("Invalid UTF-8");
    while (remaining-- > 0)
    {
      const auto next = static_cast<unsigned char>(Peek());
      if (next < 0x80 || next > 0xbf) Fail("Invalid UTF-8 continuation byte");
      code = (code << 6) | (next & 0x3f);
      ++m_pos;
    }
    if (code < minimum || code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff))
      Fail("Invalid UTF-8 code point");
    value.append(m_text, start, m_pos - start);
  }

  std::string ReadString()
  {
    Expect('"');
    std::string value;
    while (m_pos < m_text.size())
    {
      const auto c = static_cast<unsigned char>(m_text[m_pos++]);
      if (c == '"') return value;
      if (c < 0x20) Fail("Unescaped control character");
      if (c >= 0x80) { ReadUtf8Bytes(value, c); continue; }
      if (c != '\\') { value.push_back(static_cast<char>(c)); continue; }
      if (m_pos >= m_text.size()) Fail("Incomplete escape");
      switch (m_text[m_pos++])
      {
        case '"': value.push_back('"'); break;
        case '\\': value.push_back('\\'); break;
        case '/': value.push_back('/'); break;
        case 'b': value.push_back('\b'); break;
        case 'f': value.push_back('\f'); break;
        case 'n': value.push_back('\n'); break;
        case 'r': value.push_back('\r'); break;
        case 't': value.push_back('\t'); break;
        case 'u': ReadEscapedUnicode(value); break;
        default: Fail("Invalid string escape");
      }
    }
    Fail("Unterminated string");
  }
};

inline const JsonValue& Field(const JsonValue& object, const char* name, JsonValue::Kind kind)
{
  const auto field = object.fields.find(name);
  if (field == object.fields.end() || field->second.kind != kind)
    throw std::runtime_error(std::string("Missing or invalid field: ") + name);
  return field->second;
}

inline std::string Text(const JsonValue& object, const char* name)
{
  const std::string& field = Field(object, name, JsonValue::Kind::String).text;
  if (field.empty() || field.find('\0') != std::string::npos)
    throw std::runtime_error(std::string("Empty or invalid field: ") + name);
  return field;
}

inline const std::vector<JsonValue>& Triplet(const JsonValue& list, const char* name)
{
  if (list.kind != JsonValue::Kind::Array || list.list.size() != 3)
    throw std::runtime_error(std::string("Expected three elements in: ") + name);
  return list.list;
}

inline void ReadNumberTriplet(const JsonValue& list, const char* name, double (&values)[3])
{
  const auto& components = Triplet(list, name);
  for (size_t i = 0; i < 3; ++i)
  {
    if (components[i].kind != JsonValue::Kind::Number)
      throw std::runtime_error(std::string("Expected numeric components in: ") + name);
    values[i] = components[i].number;
  }
}

inline SurfacePoint ReadSurfacePoint(const JsonValue& point)
{
  using Kind = JsonValue::Kind;
  SurfacePoint result;
  result.object = Text(point, "object");
  result.source_obj = Text(point, "source_obj");
  double indices[3] = {};
  ReadNumberTriplet(Field(point, "triangle_vertices", Kind::Array), "triangle_vertices", indices);
  ReadNumberTriplet(Field(point, "barycentric_weights", Kind::Array), "barycentric_weights", result.weights);
  ReadNumberTriplet(Field(point, "obj_coordinate", Kind::Array), "obj_coordinate", result.obj_coordinate);
  const auto& vertices = Triplet(Field(point, "triangle_vertices_obj", Kind::Array), "triangle_vertices_obj");
  double weight_sum = 0;
  for (size_t i = 0; i < 3; ++i)
  {
    const double index = indices[i];
    if (index < 0 || index > (std::numeric_limits<int>::max)() || index != std::floor(index))
      throw std::runtime_error("Invalid Blender vertex index");
    result.vertices[i] = static_cast<int>(index);
    ReadNumberTriplet(vertices[i], "triangle vertex coordinates", result.vertex_coordinates[i]);
    if (result.weights[i] < -1e-6 || result.weights[i] > 1.0 + 1e-6)
      throw std::runtime_error("Barycentric weight outside the triangle");
    weight_sum += result.weights[i];
  }
  if (std::abs(weight_sum - 1.0) > 1e-5)
    throw std::runtime_error("Barycentric weights do not sum to one");
  if (result.vertices[0] == result.vertices[1] || result.vertices[0] == result.vertices[2] ||
      result.vertices[1] == result.vertices[2])
    throw std::runtime_error("Duplicate Blender vertex indices in a triangle");
  return result;
}

inline Pair ReadPair(const JsonValue& record, const std::string& continuity_relation)
{
  using Kind = JsonValue::Kind;
  Pair result;
  result.id = Text(record, "id");
  try
  {
    result.is_continuity = !continuity_relation.empty();
    result.relation = result.is_continuity ? continuity_relation : Text(record, "relation_kind");
    result.source = ReadSurfacePoint(Field(record, result.is_continuity ? "a" : "source", Kind::Object));
    result.target = ReadSurfacePoint(Field(record, result.is_continuity ? "b" : "target_surface", Kind::Object));
    if (!result.is_continuity &&
      (result.relation == "BONE_ATTACHMENT" || result.relation == "CARTILAGE_ATTACHMENT"))
    {
      // Respect the reviewed eligibility in V7 and keep legacy cartilage rows inactive.
      const auto former = record.fields.find("former_bone_rbf_candidate");
      if (former != record.fields.end() && former->second.kind != Kind::Boolean)
        throw std::runtime_error("Invalid former_bone_rbf_candidate");
      const auto reference = record.fields.find("rbf_reference_class");
      const bool caveat = reference != record.fields.end() &&
        reference->second.text == "integrated_reference_with_original_caveat";
      result.is_direct_bone = !caveat && (former != record.fields.end() ?
        former->second.boolean : result.relation == "BONE_ATTACHMENT");
    }
  }
  catch (const std::runtime_error& error)
  {
    throw std::runtime_error("Attachment " + result.id + ": " + error.what());
  }
  return result;
}
} // namespace detail

// Pair names and original OBJ paths are returned in UTF-8. Vertex indices are
// Blender object-local hints; use the saved vertex positions to bind to the OBJ.
inline bool ReadV7(const std::wstring& path, std::vector<Pair>& pairs, std::string& error)
{
  using Kind = detail::JsonValue::Kind;
  try
  {
    std::ifstream input(path.c_str(), std::ios::binary | std::ios::ate);
    if (!input) throw std::runtime_error("Could not open the attachment JSON");
    const auto end = input.tellg();
    if (end <= 0 || end > std::streamoff(64 * 1024 * 1024))
      throw std::runtime_error("Attachment JSON is empty or larger than 64 MiB");
    std::string text(static_cast<size_t>(end), '\0');
    input.seekg(0);
    if (!input.read(&text[0], static_cast<std::streamsize>(text.size())))
      throw std::runtime_error("Could not read the complete attachment JSON");

    const auto root = detail::JsonReader(text).Read();
    if (detail::Text(root, "schema") != "anatomical_attachment_integrated_v7")
      throw std::runtime_error("Expected Blender attachment_correspondences_v7.json");
    const auto& attachments = detail::Field(root, "attachment_pairs", Kind::Array).list;
    if (attachments.empty()) throw std::runtime_error("No attachment pairs in the JSON");
    std::vector<Pair> loaded;
    std::set<std::string> ids;
    auto append = [&](const detail::JsonValue& record, const std::string& relation)
    {
      Pair pair = detail::ReadPair(record, relation);
      if (!ids.insert(pair.id).second)
        throw std::runtime_error("Duplicate attachment ID: " + pair.id);
      loaded.push_back(std::move(pair));
    };
    for (const auto& attachment : attachments) append(attachment, {});
    const auto groups = root.fields.find("continuity_groups");
    if (groups != root.fields.end())
    {
      for (const auto& group : detail::Field(root, "continuity_groups", Kind::Array).list)
      {
        const std::string relation = detail::Text(group, "kind");
        for (const auto& record : detail::Field(group, "pairs", Kind::Array).list)
          append(record, relation);
      }
    }
    pairs.swap(loaded);
    error.clear();
    return true;
  }
  catch (const std::runtime_error& failure)
  {
    error = failure.what();
    return false;
  }
}
} // namespace blender_attachment
