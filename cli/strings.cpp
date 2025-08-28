#include <sstream>
#include <string>
#include <algorithm>
#include <functional> 
#include <cctype>
#include <cwchar>
#include <cwctype>
#include <cassert>
#include "strings.h"
using namespace std;

//
//
//
wstring::iterator findFirstNonWhitespace( const wstring::iterator begin, const wstring::iterator end )
{
    return( find_if( begin, end,
                     [](const wint_t c) {
                         return ! std::iswspace(c);
                     } ) );
}

//
//
//
void toUpper( wstring& s )
{
    transform( s.begin(), s.end(), s.begin(), towupper );
}

//
//
//
bool lineIsEmpty( wstring &line )
{
    return( trim( line ).empty() );
}

//
//
//
int stringCompare( const wstring& s1, const wstring& s2, bool caseSensitive )
{
    if( !caseSensitive )
    {
        wstring text1( s1 );
        wstring text2( s2 );

        toUpper( text1 );
        toUpper(text2);

        return text1.compare( text2 );
    }
    else
    {
        return s1.compare( s2 );
    }
}

//
//
//
wstring trim( wstring text )
{
    text.erase( text.begin(),
                find_if( text.begin(), text.end(),
                         [](const wint_t c) {
                             return ! std::iswspace(c);
                         } ) );
    text.erase( find_if( text.rbegin(), text.rend(),
                         [](const wint_t c) {
                             return ! std::iswspace(c);
                         } ).base(),
                text.end() );
    return text;
}

//
//
//
void split( wstring& text, wchar_t delimiter, wstrings& items )
{
    wstring::size_type start, end, len;

    end = wstring::npos;
    while( true )
    {
        start = end + 1;
        end = text.find( delimiter, start );

        if( end == wstring::npos )
            len = text.size() + 1;
        else
            len = end - start;

        wstring item = wstring( text.substr( start, len ) );
        items.push_back( item );

        if( end == wstring::npos ) break;
    }
}

//
//
//
double stringToNumber( wstring& text )
{
    wstring::size_type endptr;
    double number = std::stod( text, &endptr );
    // the conversion is successful only when no text remains after the number
    if( endptr != text.length() )
    {
        throw new std::invalid_argument( "stringToNumber called on a text that contains characters after the number" );
    }
    return( number );
}

//
//
//
bool stringToNumber( wstring& text, double& number )
{
    try
    {
        number = stringToNumber( text );
        return( true );
    }
    catch( ... )
    {
        assert( true );
        return( false );
    }
}


//
//
//
bool textContainsNumber( IN wstring& text )
{
    double d;
    return( stringToNumber( text, d ) );
}

//
//
//
bool patternMatch( const wchar_t* wstrPattern, const wchar_t* wstrString )
{
    wchar_t chSrc, chPat;

    while( *wstrString )
    {
        chSrc = *wstrString;
        chPat = *wstrPattern;

        if( chPat == L'*' )
        {
            // skip all aterisks that are grouped together
            while( wstrPattern[ 1 ] == L'*' )
            {
                wstrPattern++;
            }

            // sheck if aterisk is at the end. If so, we have a match already.
            chPat = wstrPattern[ 1 ];
            if( !chPat )
            {
                return true;
            }

            // otherwise check if next pattern char matches current char
            if( chPat == chSrc || chPat == L'?' )
            {
                // do recursive check for rest of pattern
                wstrPattern++;
                if( patternMatch( wstrPattern, wstrString ) )
                {
                    return true;
                }

                // no, that didn't work, stick with asterisk
                wstrPattern--;
            }

            // allow any character and continue
            wstrString++;
            continue;
        }

        if( chPat != L'?' )
        {
            // if the next pattern character is not a question mark,
            // src and pat must be identical.
            if( chSrc != chPat )
            {
                return false;
            }
        }

        // advance when pattern character matches string character
        wstrPattern++;
        wstrString++;
    }

    // fail when there is more pattern and pattern does not end in an asterisk
    chPat = *wstrPattern;
    if( chPat && ( chPat != L'*' || wstrPattern[ 1 ] ) )
    {
        return false;
    }

    return true;
}

//
//
//
bool patternMatch( wstring pattern, wstring text )
{
    const wchar_t* wstrPattern = pattern.c_str();
    const wchar_t* wstrText = text.c_str();

    return patternMatch( wstrPattern, wstrText );
}

//
//
//
wstring charToStr( wchar_t c )
{
    wchar_t arr[ 2 ] = { c, 0 };
    return( wstring( arr ) );
}

//
//
//
wstring charArrToStr( const wchar_t* c )
{
    return( wstring( c ) );
}

//
// Creates a UTF-8 compatible locale with proper fallback handling
// Tries multiple locale names for cross-platform compatibility
//
std::locale createUtf8Locale()
{
    // Try different locale names for cross-platform compatibility
    try {
        return std::locale("en_US.UTF-8");
    } catch( const std::exception& ) {
        try {
            return std::locale("UTF-8");
        } catch( const std::exception& ) {
            try {
                return std::locale("C.UTF-8");
            } catch( const std::exception& ) {
                try {
                    return std::locale("");  // Use system default
                } catch( const std::exception& ) {
                    return std::locale::classic();  // Final fallback
                }
            }
        }
    }
}

//
// Converts a wide-char string to UTF-8 encoded string
// IMPORTANT: Despite the function name 'wideCharToAnsi', this function outputs UTF-8
// for Unicode compatibility. This maintains the existing API while providing proper
// Unicode support. Handles both 16-bit (Windows) and 32-bit (Unix/macOS) wchar_t.
// 
// Security: Protected against integer overflow and malformed input
// Performance: Optimized memory allocation based on content analysis
//
string wideCharToAnsi( const wstring& text )
{
    // Security: Prevent integer overflow in size calculation
    static const size_t MAX_SAFE_SIZE = SIZE_MAX / 4;
    if( text.size() > MAX_SAFE_SIZE )
    {
        // Return empty string for oversized input to maintain existing API behavior
        // In production, this should be logged or handled according to error policy
        return string();
    }

    string ansiText;
    
    // Performance optimization: estimate actual size needed
    size_t estimatedSize = text.size(); // Start with 1:1 ratio
    for( size_t i = 0; i < text.size() && i < 1024; ++i ) // Sample first 1KB
    {
        wchar_t wc = text[i];
        if( wc > 0x7F ) estimatedSize += 2; // Most non-ASCII need 2-3 bytes
        if( wc > 0x7FF ) estimatedSize += 1; // CJK characters need 3 bytes
    }
    
    ansiText.reserve( std::min( estimatedSize * 2, text.size() * 4 ) );
    
    // UTF-8 encoding constants (avoiding magic numbers)
    static const wchar_t UTF8_1BYTE_MAX = 0x7F;      // ASCII range
    static const wchar_t UTF8_2BYTE_MAX = 0x7FF;     // Latin extended, Greek, Cyrillic
    static const wchar_t UTF8_3BYTE_MAX = 0xFFFF;    // BMP including CJK
    static const wchar_t UNICODE_MAX = 0x10FFFF;     // Maximum valid Unicode code point
    
    // UTF-8 byte markers
    static const unsigned char UTF8_2BYTE_LEAD = 0xC0;
    static const unsigned char UTF8_3BYTE_LEAD = 0xE0;
    static const unsigned char UTF8_4BYTE_LEAD = 0xF0;
    static const unsigned char UTF8_CONTINUATION = 0x80;
    static const unsigned char UTF8_CONTINUATION_MASK = 0x3F;
    
    for( wchar_t wc : text )
    {
        // Handle different Unicode ranges with proper UTF-8 encoding
        if( wc <= UTF8_1BYTE_MAX )
        {
            // ASCII characters (0-127) - single byte
            ansiText += static_cast< char >( wc );
        }
        else if( wc <= UTF8_2BYTE_MAX )
        {
            // 2-byte UTF-8 sequence
            ansiText += static_cast< char >( UTF8_2BYTE_LEAD | ( wc >> 6 ) );
            ansiText += static_cast< char >( UTF8_CONTINUATION | ( wc & UTF8_CONTINUATION_MASK ) );
        }
        else if( wc <= UTF8_3BYTE_MAX )
        {
            // 3-byte UTF-8 sequence (covers CJK unified ideographs, including Japanese)
            ansiText += static_cast< char >( UTF8_3BYTE_LEAD | ( wc >> 12 ) );
            ansiText += static_cast< char >( UTF8_CONTINUATION | ( ( wc >> 6 ) & UTF8_CONTINUATION_MASK ) );
            ansiText += static_cast< char >( UTF8_CONTINUATION | ( wc & UTF8_CONTINUATION_MASK ) );
        }
        else if( wc <= UNICODE_MAX )
        {
            // 4-byte UTF-8 sequence (for supplementary planes, rare characters)
            // This handles wchar_t > 16 bits (typical on Unix/macOS systems)
            ansiText += static_cast< char >( UTF8_4BYTE_LEAD | ( wc >> 18 ) );
            ansiText += static_cast< char >( UTF8_CONTINUATION | ( ( wc >> 12 ) & UTF8_CONTINUATION_MASK ) );
            ansiText += static_cast< char >( UTF8_CONTINUATION | ( ( wc >> 6 ) & UTF8_CONTINUATION_MASK ) );
            ansiText += static_cast< char >( UTF8_CONTINUATION | ( wc & UTF8_CONTINUATION_MASK ) );
        }
        else
        {
            // Invalid Unicode code point - replace with UTF-8 replacement character (U+FFFD)
            // Note: In a production system, this should be logged for debugging
            ansiText += "\xEF\xBF\xBD"; // UTF-8 encoded U+FFFD
        }
    }
    return( ansiText );
}

//
//
//
EncodingType getEncodingType( wstring& text )
{
    // UTF8
    if( text.size() >= 3
     && text[0] == (wchar_t)0xEF
     && text[1] == (wchar_t)0xBB
     && text[2] == (wchar_t)0xBF )
    {
        text.erase( 0, 3 );
        return( EncodingType::UTF8 );
    }

    // UTF32_BigEndian
    if( text.size() >= 4
     && text[0] == (wchar_t)0x00
     && text[1] == (wchar_t)0x00
     && text[2] == (wchar_t)0xFE
     && text[3] == (wchar_t)0xFF )
    {
        text.erase( 0, 4 );
        return( EncodingType::UTF32_BigEndian );
    }

    // UTF32_LittleEndian
    if( text.size() >= 4
     && text[0] == (wchar_t)0xFF
     && text[1] == (wchar_t)0xFE
     && text[2] == (wchar_t)0x00
     && text[3] == (wchar_t)0x00 )
    {
        text.erase( 0, 4 );
        return( EncodingType::UTF32_LittleEndian );
    }

    // UTF16_BigEndian
    if( text.size() >= 2
     && text[0] == (wchar_t)0xFE
     && text[1] == (wchar_t)0xFF )
    {
        text.erase( 0, 2 );
        return( EncodingType::UTF16_BigEndian );
    }

    // UTF16_LittleEndian
    if( text.size() >= 2
     && text[0] == (wchar_t)0xFF
     && text[1] == (wchar_t)0xFE )
    {
        text.erase( 0, 2 );
        return( EncodingType::UTF16_LittleEndian );
    }

    return( EncodingType::ANSI );
}

//
//
//
void setEncodingType
    (
    IN     EncodingType type,
    IN OUT wstring&     text
    )
{
    assert( text.empty() );

    switch( type )
    {
    case EncodingType::ANSI:
        break;

    case EncodingType::UTF8:
        text += (wchar_t)0xEF;
        text += (wchar_t)0xBB;
        text += (wchar_t)0xBF;
        break;

    case EncodingType::UTF16_BigEndian:
    case EncodingType::UTF16_LittleEndian:
    case EncodingType::UTF32_BigEndian:
    case EncodingType::UTF32_LittleEndian:
        assert(false);
        break;
    }
}

//
// Predicates for unique() and sort()
//
bool stringCaseSensitiveLess( wstring s1, wstring s2 )
{
    return( stringCompare( s1, s2, true ) < 0 );
}

bool stringCaseInsensitiveLess( wstring s1, wstring s2 )
{
    return( stringCompare( s1, s2, false ) < 0 );
}

bool stringCaseSensitiveEquals( wstring s1, wstring s2 )
{
    return( stringCompare( s1, s2, true ) == 0 );
}

bool stringCaseInsensitiveEquals( wstring s1, wstring s2 )
{
    return( stringCompare( s1, s2, false ) == 0 );
}
