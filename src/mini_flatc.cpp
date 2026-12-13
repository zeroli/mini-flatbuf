#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

const std::map<std::string, std::string> scalar_types = {
    {"byte", "std::int8_t"}, {"ubyte", "std::uint8_t"},
    {"short", "std::int16_t"}, {"ushort", "std::uint16_t"},
    {"int", "std::int32_t"}, {"uint", "std::uint32_t"},
    {"long", "std::int64_t"}, {"ulong", "std::uint64_t"},
    {"float", "float"}, {"double", "double"}};

struct Field { std::string name, type; bool vector = false; };
struct Definition { std::string name; std::vector<Field> fields; };
struct Schema { std::vector<Definition> tables; std::string root, identifier; };

class Parser {
 public:
  explicit Parser(std::string source) : source_(std::move(source)) { next(); }

  Schema parse() {
    Schema schema;
    std::set<std::string> names;
    while (!token_.empty()) {
      if (accept("table")) {
        Definition table;
        table.name = identifier();
        if (table.name == "string" || table.name == "std" || table.name == "mini_flatbuf" ||
            table.name == "get_root" || scalar_types.count(table.name))
          fail("table name conflicts with generated code");
        if (!names.insert(table.name).second) fail("duplicate table");
        expect("{");
        std::set<std::string> fields;
        while (!accept("}")) {
          Field field;
          field.name = identifier();
          if (!fields.insert(field.name).second) fail("duplicate field");
          expect(":");
          field.vector = accept("[");
          field.type = identifier(true);
          if (field.vector) expect("]");
          expect(";");
          table.fields.push_back(field);
        }
        schema.tables.push_back(table);
      } else if (accept("root_type")) {
        if (!schema.root.empty()) fail("duplicate root_type");
        schema.root = identifier();
        expect(";");
      } else if (accept("file_identifier")) {
        if (!schema.identifier.empty()) fail("duplicate file_identifier");
        if (token_.size() != 6 || token_.front() != '"' || token_.back() != '"')
          fail("file identifier must contain four alphanumeric characters");
        schema.identifier = token_.substr(1, 4);
        if (!std::all_of(schema.identifier.begin(), schema.identifier.end(),
                         [](unsigned char c) { return std::isalnum(c) || c == '_'; }))
          fail("invalid file identifier");
        next();
        expect(";");
      } else {
        fail("expected table, root_type or file_identifier");
      }
    }
    if (!names.count(schema.root)) fail("missing or unknown root type");
    for (const auto& table : schema.tables) {
      for (const auto& field : table.fields) {
        if (field.vector && !scalar_types.count(field.type))
          fail("only scalar vectors are supported");
        if (!scalar_types.count(field.type) && field.type != "string" && !names.count(field.type))
          fail("unknown field type: " + field.type);
        if (field.name == table.name || field.name == "create" ||
            field.name == "table_" || field.name == "builder")
          fail("field name conflicts with generated class");
      }
    }
    return schema;
  }

 private:
  [[noreturn]] void fail(const std::string& message) const {
    throw std::runtime_error("line " + std::to_string(line_) + ": " + message);
  }
  bool accept(const std::string& value) {
    if (token_ != value) return false;
    next();
    return true;
  }
  void expect(const std::string& value) {
    if (!accept(value)) fail("expected '" + value + "', got '" + token_ + "'");
  }
  std::string identifier(bool is_type = false) {
    static const std::set<std::string> keywords = {
        "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor",
        "bool", "break", "case", "catch", "char", "char16_t", "char32_t", "class",
        "compl", "const", "const_cast", "constexpr", "continue", "decltype", "default", "delete", "do",
        "double", "else", "enum", "explicit", "export", "extern", "false", "float", "for",
        "friend", "goto", "if", "inline", "int", "long", "namespace", "new", "noexcept",
        "mutable", "not", "not_eq", "nullptr", "operator", "or", "or_eq", "private",
        "protected", "public", "register", "reinterpret_cast", "return", "short", "signed",
        "sizeof", "static", "static_assert", "static_cast", "struct", "switch", "template",
        "this", "throw", "true", "try", "typedef", "typeid", "typename", "union",
        "thread_local", "unsigned", "using", "virtual", "void", "volatile", "wchar_t",
        "while", "xor", "xor_eq"};
    if (token_.empty() || !(std::isalpha(static_cast<unsigned char>(token_[0])) || token_[0] == '_'))
      fail("expected identifier");
    const auto result = token_;
    if (keywords.count(result) && !(is_type && scalar_types.count(result)))
      fail("C++ keyword is not a valid name: " + result);
    next();
    return result;
  }
  void next() {
    while (pos_ < source_.size()) {
      if (source_[pos_] == '/' && pos_ + 1 < source_.size() && source_[pos_ + 1] == '/') {
        while (pos_ < source_.size() && source_[pos_] != '\n') ++pos_;
      } else if (std::isspace(static_cast<unsigned char>(source_[pos_]))) {
        if (source_[pos_] == '\n') ++line_;
        ++pos_;
      } else break;
    }
    token_.clear();
    if (pos_ == source_.size()) return;
    const char c = source_[pos_++];
    token_ += c;
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
      while (pos_ < source_.size() &&
             (std::isalnum(static_cast<unsigned char>(source_[pos_])) || source_[pos_] == '_'))
        token_ += source_[pos_++];
    } else if (c == '"') {
      while (pos_ < source_.size() && source_[pos_] != '"' && source_[pos_] != '\n')
        token_ += source_[pos_++];
      if (pos_ == source_.size() || source_[pos_] != '"') fail("unterminated string");
      token_ += source_[pos_++];
    }
  }
  std::string source_, token_;
  std::size_t pos_ = 0, line_ = 1;
};

std::string value_type(const Field& f) {
  const auto scalar = scalar_types.find(f.type);
  if (f.vector) return "std::optional<mini_flatbuf::ScalarVector<" + scalar->second + ">>";
  if (scalar != scalar_types.end()) return scalar->second;
  if (f.type == "string") return "std::optional<std::string_view>";
  return "std::optional<" + f.type + ">";
}

void generate(std::ostream& out, const Schema& schema) {
  out << "#pragma once\n#include \"mini_flatbuf/builder.h\"\n"
         "#include \"mini_flatbuf/reader.h\"\n#include <optional>\n#include <string_view>\n\n";
  for (const auto& table : schema.tables) out << "class " << table.name << ";\n";
  for (const auto& table : schema.tables) {
    out << "\nclass " << table.name << " {\n public:\n"
        << "  explicit " << table.name << "(mini_flatbuf::Table table) : table_(table) {}\n";
    for (const auto& f : table.fields)
      out << "  " << value_type(f) << " " << f.name << "() const;\n";
    out << "  static mini_flatbuf::Builder::Offset create(mini_flatbuf::Builder& builder";
    for (const auto& f : table.fields) {
      const auto scalar = scalar_types.find(f.type);
      out << ", " << (!f.vector && scalar != scalar_types.end()
                         ? scalar->second : "mini_flatbuf::Builder::Offset")
          << " " << f.name;
    }
    out << ");\n private:\n  mini_flatbuf::Table table_;\n};\n";
  }
  for (const auto& table : schema.tables) {
    for (std::size_t i = 0; i < table.fields.size(); ++i) {
      const auto& f = table.fields[i];
      const auto scalar = scalar_types.find(f.type);
      out << "inline " << value_type(f) << " " << table.name << "::" << f.name << "() const { ";
      if (f.vector) out << "return table_.vector<" << scalar->second << ">(" << i << ");";
      else if (scalar != scalar_types.end()) out << "return table_.scalar<" << scalar->second << ">(" << i << ");";
      else if (f.type == "string") out << "return table_.string(" << i << ");";
      else out << "auto value = table_.table(" << i << "); if (!value) return std::nullopt; return "
               << f.type << "(*value);";
      out << " }\n";
    }
    out << "inline mini_flatbuf::Builder::Offset " << table.name
        << "::create(mini_flatbuf::Builder& builder";
    for (const auto& f : table.fields) {
      const auto scalar = scalar_types.find(f.type);
      out << ", " << (!f.vector && scalar != scalar_types.end()
                         ? scalar->second : "mini_flatbuf::Builder::Offset")
          << " " << f.name;
    }
    out << ") {\n  builder.start_table(" << table.fields.size() << ");\n";
    for (std::size_t i = table.fields.size(); i > 0; --i) {
      const auto& f = table.fields[i - 1];
      const auto scalar = scalar_types.find(f.type);
      out << "  builder." << (!f.vector && scalar != scalar_types.end() ? "add_scalar" : "add_offset")
          << "(" << i - 1 << ", " << f.name << ");\n";
    }
    out << "  return builder.end_table();\n}\n";
  }
  out << "inline " << schema.root << " get_root(const mini_flatbuf::Reader& reader) { return "
      << schema.root << "(reader.root(\"" << schema.identifier << "\")); }\n";
}

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc != 3) throw std::runtime_error("usage: mini_flatc schema.fbs output.h");
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) throw std::runtime_error("cannot open input");
    std::string source((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    if (input.bad()) throw std::runtime_error("cannot read input");
    const auto schema = Parser(std::move(source)).parse();
    std::ofstream output(argv[2], std::ios::binary);
    if (!output) throw std::runtime_error("cannot open output");
    generate(output, schema);
    output.close();
    if (!output) throw std::runtime_error("cannot write output");
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "mini_flatc: " << e.what() << '\n';
    return 1;
  }
}
