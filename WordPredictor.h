// WordPredictor.h
// Standalone word-completion helper for a P3Speller extension.
// No BCI2000 dependencies, C++98 compatible.
//
// Word list file format: one entry per line, "word [frequency]"
//   the 5000
//   there 1200
//   therapy 80
// If frequency is omitted, it defaults to 1.

#ifndef WORD_PREDICTOR_H
#define WORD_PREDICTOR_H

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

class WordPredictor
{
 public:
  // Loads the word list. Returns false if the file is missing or empty.
  bool Load( const std::string& inPath )
  {
    std::ifstream in( inPath.c_str() );
    if( !in )
      return false;
    mWords.clear();
    std::string line;
    while( std::getline( in, line ) )
    {
      std::istringstream ls( line );
      Entry e;
      e.freq = 1.0;
      if( !( ls >> e.word ) )
        continue;
      double f;
      if( ls >> f )
        e.freq = f;
      e.word = Lower( e.word );
      mWords.push_back( e );
    }
    std::sort( mWords.begin(), mWords.end(), ByWord() );
    return !mWords.empty();
  }

  // Returns up to inCount completions for the partial word at the end of
  // inTypedText. Returns an empty list if there is no partial word.
  // Exact matches of the prefix itself are skipped.
  std::vector<std::string> Suggest( const std::string& inTypedText, size_t inCount = 3 ) const
  {
    std::vector<std::string> result;
    std::string prefix = Lower( CurrentPrefix( inTypedText ) );
    if( prefix.empty() )
      return result;

    Entry key;
    key.word = prefix;
    key.freq = 0;
    std::vector<Entry>::const_iterator it =
      std::lower_bound( mWords.begin(), mWords.end(), key, ByWord() );

    std::vector<Entry> hits;
    for( ; it != mWords.end() && it->word.compare( 0, prefix.size(), prefix ) == 0; ++it )
      if( it->word.size() > prefix.size() )
        hits.push_back( *it );

    std::sort( hits.begin(), hits.end(), ByFreqDesc() );
    for( size_t i = 0; i < hits.size() && i < inCount; ++i )
      result.push_back( hits[i].word );
    return result;
  }

  // The trailing run of letters in the text. Spaces and '_' both end a word,
  // since the speller may display a space as '_'.
  static std::string CurrentPrefix( const std::string& inText )
  {
    size_t i = inText.size();
    while( i > 0 && std::isalpha( static_cast<unsigned char>( inText[i - 1] ) ) )
      --i;
    return inText.substr( i );
  }

 private:
  struct Entry
  {
    std::string word;
    double freq;
  };
  struct ByWord
  {
    bool operator()( const Entry& a, const Entry& b ) const { return a.word < b.word; }
  };
  struct ByFreqDesc
  {
    bool operator()( const Entry& a, const Entry& b ) const
    {
      if( a.freq != b.freq )
        return a.freq > b.freq;
      return a.word < b.word;
    }
  };

  static std::string Lower( std::string s )
  {
    for( size_t i = 0; i < s.size(); ++i )
      s[i] = static_cast<char>( std::tolower( static_cast<unsigned char>( s[i] ) ) );
    return s;
  }

  std::vector<Entry> mWords;
};

#endif // WORD_PREDICTOR_H
