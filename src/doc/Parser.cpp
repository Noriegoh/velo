#include "doc/Parser.h"

#include <charconv>
#include <cctype>
#include <format>
#include <stdexcept>
#include <string>
#include <system_error>

namespace velo::doc {

namespace {

bool isWhitespace(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

bool isNameStart(char c)
{
    return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_';
}

bool isNameChar(char c)
{
    return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || c == '-' || c == '.' || c == ':';
}

void appendUtf8(std::string& out, char32_t codePoint)
{
    if (codePoint <= 0x7f)
    {
        out += static_cast<char>(codePoint);
    }
    else if (codePoint <= 0x7ff)
    {
        out += static_cast<char>(0xc0 | (codePoint >> 6));
        out += static_cast<char>(0x80 | (codePoint & 0x3f));
    }
    else if (codePoint <= 0xffff)
    {
        out += static_cast<char>(0xe0 | (codePoint >> 12));
        out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3f));
        out += static_cast<char>(0x80 | (codePoint & 0x3f));
    }
    else
    {
        out += static_cast<char>(0xf0 | (codePoint >> 18));
        out += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3f));
        out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3f));
        out += static_cast<char>(0x80 | (codePoint & 0x3f));
    }
}

class Parser {
public:
    Parser(std::string_view source, std::string_view sourceName)
        : m_source(source)
        , m_sourceName(sourceName)
    {
    }

    Document parse()
    {
        Document document;
        skipWhitespaceAndComments();

        while (!atEnd())
        {
            if (peek() == '<')
            {
                document.roots.push_back(parseElement());
            }
            else
            {
                const std::string text = parseText();
                if (text.find_first_not_of(" \t\r\n") != std::string::npos)
                {
                    error("unexpected text outside an element");
                }
            }
            skipWhitespaceAndComments();
        }

        return document;
    }

private:
    std::string_view m_source;
    std::string_view m_sourceName;
    std::size_t m_position = 0;
    int m_line = 1;

    [[nodiscard]] bool atEnd() const { return m_position >= m_source.size(); }

    [[nodiscard]] char peek(std::size_t offset = 0) const
    {
        const std::size_t index = m_position + offset;
        return index < m_source.size() ? m_source[index] : '\0';
    }

    [[nodiscard]] bool startsWith(std::string_view text) const
    {
        return m_source.substr(m_position, text.size()) == text;
    }

    char advance()
    {
        const char c = m_source[m_position++];
        if (c == '\n')
        {
            ++m_line;
        }
        return c;
    }

    bool match(char c)
    {
        if (peek() != c)
        {
            return false;
        }
        advance();
        return true;
    }

    void expect(char c)
    {
        if (!match(c))
        {
            error(std::format("expected '{}'", c));
        }
    }

    [[noreturn]] void error(std::string_view message) const
    {
        throw std::runtime_error(std::format("{}:{}: {}", m_sourceName, m_line, message));
    }

    void skipWhitespace()
    {
        while (!atEnd() && isWhitespace(peek()))
        {
            advance();
        }
    }

    void skipComment()
    {
        if (!startsWith("<!--"))
        {
            return;
        }
        while (!atEnd() && !startsWith("-->"))
        {
            advance();
        }
        if (atEnd())
        {
            error("unterminated comment");
        }
        advance();
        advance();
        advance();
    }

    void skipWhitespaceAndComments()
    {
        for (;;)
        {
            skipWhitespace();
            if (startsWith("<!--"))
            {
                skipComment();
                continue;
            }
            break;
        }
    }

    std::string parseName()
    {
        if (!isNameStart(peek()))
        {
            error("expected a name");
        }

        std::string name;
        while (!atEnd() && isNameChar(peek()))
        {
            name += advance();
        }
        return name;
    }

    Attribute parseAttribute()
    {
        Attribute attribute;
        attribute.line = m_line;
        attribute.name = parseName();
        skipWhitespace();

        if (match('='))
        {
            skipWhitespace();
            attribute.value = parseQuotedValue();
        }
        else
        {
            attribute.value = "true";
        }

        return attribute;
    }

    std::string parseQuotedValue()
    {
        const char quote = peek();
        if (quote != '"' && quote != '\'')
        {
            error("expected a quoted attribute value");
        }
        advance();

        std::string raw;
        while (!atEnd() && peek() != quote)
        {
            raw += advance();
        }
        if (atEnd())
        {
            error("unterminated attribute value");
        }
        advance();

        return decodeEntities(raw);
    }

    std::string parseText()
    {
        const std::size_t start = m_position;
        while (!atEnd() && peek() != '<')
        {
            advance();
        }
        return decodeEntities(m_source.substr(start, m_position - start));
    }

    std::string decodeEntities(std::string_view raw)
    {
        std::string result;
        result.reserve(raw.size());

        for (std::size_t i = 0; i < raw.size();)
        {
            if (raw[i] != '&')
            {
                result += raw[i++];
                continue;
            }

            const std::size_t semicolon = raw.find(';', i + 1);
            if (semicolon == std::string_view::npos)
            {
                result += raw[i++];
                continue;
            }

            const std::string_view entity = raw.substr(i + 1, semicolon - i - 1);
            bool recognized = true;

            if (entity == "amp")
            {
                result += '&';
            }
            else if (entity == "lt")
            {
                result += '<';
            }
            else if (entity == "gt")
            {
                result += '>';
            }
            else if (entity == "quot")
            {
                result += '"';
            }
            else if (entity == "apos")
            {
                result += '\'';
            }
            else if (entity.starts_with("#x") || entity.starts_with("#X"))
            {
                std::uint32_t codePoint = 0;
                const auto parsed = std::from_chars(
                    entity.data() + 2,
                    entity.data() + entity.size(),
                    codePoint,
                    16
                );
                recognized = parsed.ec == std::errc{} && parsed.ptr == entity.data() + entity.size();
                if (recognized)
                {
                    appendUtf8(result, static_cast<char32_t>(codePoint));
                }
            }
            else if (entity.starts_with("#"))
            {
                std::uint32_t codePoint = 0;
                const auto parsed = std::from_chars(
                    entity.data() + 1,
                    entity.data() + entity.size(),
                    codePoint,
                    10
                );
                recognized = parsed.ec == std::errc{} && parsed.ptr == entity.data() + entity.size();
                if (recognized)
                {
                    appendUtf8(result, static_cast<char32_t>(codePoint));
                }
            }
            else
            {
                recognized = false;
            }

            if (!recognized)
            {
                result.append(raw.substr(i, semicolon - i + 1));
            }
            i = semicolon + 1;
        }

        return result;
    }

    Element parseElement()
    {
        Element element;
        element.line = m_line;

        expect('<');
        element.name = parseName();

        for (;;)
        {
            skipWhitespace();
            if (atEnd())
            {
                error(std::format("unterminated start tag <{}>", element.name));
            }
            if (peek() == '/')
            {
                advance();
                expect('>');
                return element;
            }
            if (peek() == '>')
            {
                advance();
                break;
            }
            element.attributes.push_back(parseAttribute());
        }

        std::string text;
        while (!atEnd())
        {
            if (startsWith("</"))
            {
                advance();
                advance();
                const std::string closingName = parseName();
                skipWhitespace();
                expect('>');
                if (closingName != element.name)
                {
                    error(
                        std::format(
                            "mismatched closing tag </{}>, expected </{}>",
                            closingName,
                            element.name
                        )
                    );
                }
                element.text = std::move(text);
                return element;
            }
            if (startsWith("<!--"))
            {
                skipComment();
                continue;
            }
            if (peek() == '<')
            {
                element.children.push_back(parseElement());
                continue;
            }
            text += parseText();
        }

        error(std::format("unterminated element <{}>", element.name));
    }
};

} // namespace

Document parse(std::string_view source, std::string_view sourceName)
{
    return Parser(source, sourceName).parse();
}

} // namespace velo::doc
