/* Define __cdecl for non-Microsoft compilers */
#if ( !defined( _MSC_VER ) && !defined( __cdecl ))
#define __cdecl
#endif

#include <ctime>
#include <cstring>
#include <locale>
#include <stdexcept>
using namespace std;

#include "cmdline.h"
#include "gcd.h"
#include "strings.h"
using namespace pictcli_gcd;

//
//
//
void printTimeDifference( time_t start, time_t end )
{
    int diff = static_cast<int> ( difftime( end, start ) );

    // hours
    int hrs = diff / 3600;
    wcout << hrs << L":";

    // minutes
    diff -= hrs * 3600;
    int mins = diff / 60;
    wcout << ( mins < 10 ? L"0" : L"" ) << mins << L":";

    // seconds
    diff -= mins * 60;
    wcout << ( diff < 10 ? L"0" : L"" ) << diff;

    wcout << endl;
}

//
//
//
int __cdecl execute
    (
    IN     int      argc,
    IN     wchar_t* args[],
    IN OUT wstring& output
    )
{
    time_t start = time( nullptr );

    CModelData modelData;

    if( !ParseArgs( argc, args, modelData ) )
    {
        return( (int)ErrorCode::ErrorCode_BadOption );
    }

    if( !modelData.ReadModel( wstring( args[ 1 ] )))
    {
        return( (int)ErrorCode::ErrorCode_BadModel );
    }

    if( !modelData.ReadRowSeedFile( modelData.RowSeedsFile ))
    {
        return( (int)ErrorCode::ErrorCode_BadRowSeedFile );
    }

    GcdRunner gcdRunner( modelData );

    ErrorCode err = gcdRunner.Generate();
    if( err != ErrorCode::ErrorCode_Success )
    {
        return (int)err;
    }

    time_t end = time( nullptr );

    // if r has been provided then print out the seed
    // TODO: change to not use SWITCH_RANDOMIZE const
    if( modelData.ProvidedArguments.find( SWITCH_RANDOMIZE ) != modelData.ProvidedArguments.end() )
    {
        wcerr << L"Used seed: " << static_cast<int>( modelData.RandSeed ) << endl;
    }

    CResult result = gcdRunner.GetResult();

    if( modelData.Statistics )
    {
        modelData.PrintStatistics();
        result.PrintStatistics();
        PrintStatisticsCaption( wstring( L"Generation time" ));
        printTimeDifference( start, end );
    }
    else
    {
        result.PrintConstraintWarnings();

        wostringstream outputStream;
        if( modelData.Format == L"json" )
        {
            result.PrintOutputJson( modelData, outputStream );
        }
        else
        {
            result.PrintOutput( modelData, outputStream );
        }
        output.append( outputStream.str() );
    }

    return( (int)ErrorCode::ErrorCode_Success );
}

//
//
//
int __cdecl wmain
    (
    IN int      argc,
    IN wchar_t* args[]
    )
{
    // Set locale for proper Unicode output (cross-platform compatible)
    // IMPORTANT: Only set stream-specific locale to avoid affecting other code
    std::locale utf8_locale = createUtf8Locale();
    wcout.imbue(utf8_locale);
    // Note: Deliberately NOT setting global locale to avoid side effects on other libraries

    wstring output;
    int ret = execute( argc, args, output );
    wcout << output;

    return ret;
}

#if !defined(_MSC_VER)
//
// Gcc doesn't understand wchar_t args
// This entry point is a workaround for compiling with a non-MS compiler
//
int main
    (
    IN int   argc,
    IN char* args[]
    )
{
    // Use "C.UTF-8" locale for multi-byte character I/O everywhare
    // If "C.UTF-8" locale is not supported, use classic "C" locale as fallback.
    std::locale loc;
    try
    {
        loc = std::locale("C.UTF-8");
    }
    catch ( const std::runtime_error&)
    {
        loc = std::locale::classic();
    }
    std::locale::global(loc);

    // Convert all args to wchar_t's with proper multibyte character handling
    // Use RAII pattern for memory safety
    wchar_t** wargs = new wchar_t*[ argc ];
    
    // Exception-safe cleanup helper
    auto cleanup = [&wargs, argc]() {
        if( wargs ) {
            for( int i = 0; i < argc; ++i ) {
                delete[] wargs[i];
            }
            delete[] wargs;
        }
    };
    
    try {
        for ( int ii = 0; ii < argc; ++ii )
        {
            size_t len = strlen( args[ ii ] );
            
            // Security: Prevent buffer size underflow and ensure reasonable limits
            if( len == 0 ) {
                wargs[ ii ] = new wchar_t[1];
                wargs[ ii ][0] = L'\0';
                continue;
            }
            
            // Allocate enough space for potential multibyte expansion
            // Security: Check for overflow before multiplication
            static const size_t MAX_ARG_SIZE = 32768; // Reasonable limit for command line args
            if( len > MAX_ARG_SIZE ) {
                cleanup();
                return -1; // Argument too large
            }
            
            size_t bufSize = len * 2 + 1;
            wargs[ ii ] = new wchar_t[ bufSize ];
            
            // Try to convert using the current locale's multibyte conversion
            size_t converted = mbstowcs( wargs[ ii ], args[ ii ], bufSize - 1 );
            if( converted == (size_t)-1 )
            {
                // Conversion failed - fallback to simple ASCII assumption
                // This preserves backward compatibility for ASCII-only arguments
                for( size_t jj = 0; jj < len; ++jj )
                {
                    wargs[ ii ][ jj ] = static_cast< wchar_t >( 
                        static_cast< unsigned char >( args[ ii ][ jj ] ) );
                }
                wargs[ ii ][ len ] = L'\0';
            }
            else
            {
                // Ensure null termination (converted < bufSize-1 is guaranteed)
                wargs[ ii ][ converted ] = L'\0';
            }
        }
    } catch( ... ) {
        cleanup();
        return -1; // Memory allocation failed
    }

    // invoke wmain
    int ret = wmain( argc, wargs );

    // Clean up using our safe cleanup function
    cleanup();

    return( ret );
}
#endif
