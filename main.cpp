#include <unordered_map>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <locale>
#include <cwctype>
#include <iostream>

template<typename T>
class FrequencyCounter {
private:
    std::unordered_map<T, int> frequencies_;
    int total_ = 0;
public:
    void Add(const T& element, int count = 1) {
        frequencies_[element] += count;
        total_ += count;
    }
    void Clear() {
        frequencies_.clear();
        total_ = 0;
    }
    const std::unordered_map<T, int>& GetFrequencies() const {
        return frequencies_;
    }
    int GetTotalCount() const {
        return total_;
    }
    int GetUniqueCount() const {
        return frequencies_.size();
    }
};

template<typename T>
struct DataInfo {
    T data;
    int count;
    double percentage;

    bool operator<(const DataInfo& other) const {
        return count < other.count;
    }
};

template<typename T>
class DataFormatter {
public:
    template<typename Func>
    static std::vector<DataInfo<T>> Format(const std::unordered_map<T, int>& frequencies, int total,
        Func sorter = nullptr,
        int limit = 0) {
        std::vector<DataInfo<T>> result;

        for (const auto& [key, count] : frequencies) {
            double percentage = (total > 0) ? (100.0 * count / total) : 0.0;
            result.push_back({ key, count, percentage });
        }

        if (sorter) {
            std::sort(result.begin(), result.end(), sorter);
        }
        else {
            std::sort(result.begin(), result.end());
        }

        if (limit > 0 && limit < static_cast<int>(result.size())) {
            result.resize(limit);
        }

        return result;
    }
};

template<typename T>
class Analyzer {
private:
    FrequencyCounter<T> frequency_counter_;

public:
    Analyzer(const FrequencyCounter<T>& counter) : frequency_counter_(counter) {}

    const FrequencyCounter<T>& GetFrequencyCounter() const {
        return frequency_counter_;
    }

    const std::unordered_map<T, int>& GetFrequencies() const {
        return frequency_counter_.GetFrequencies();
    }
    int GetTotalCount() const {
        return frequency_counter_.GetTotalCount();
    }
    int GetUniqueCount() const {
        return frequency_counter_.GetUniqueCount();
    }

    std::vector<DataInfo<T>> GetTopN(int n) const {
        return DataFormatter<T>::Format(
            frequency_counter_.GetFrequencies(),
            frequency_counter_.GetTotalCount(),
            [](const DataInfo<T>& a, const DataInfo<T>& b) {
                return a.count > b.count;
            },
            n
        );
    }

    std::vector<DataInfo<T>> GetSortedDataInfo() const {
        return DataFormatter<T>::Format(
            frequency_counter_.GetFrequencies(),
            frequency_counter_.GetTotalCount()
        );
    }
};

template<typename StringType>
class WordAnalyzer {
private:
    
    Analyzer<StringType> analyzer_;
    using CharType = typename StringType::value_type;
public:

    WordAnalyzer(const StringType& text)
        : analyzer_(TokenizeText(text)) {}

    const Analyzer<StringType>& GetAnalyzer() const {
        return analyzer_;
    }

private:
    static FrequencyCounter<StringType> TokenizeText(const StringType& text) {
        FrequencyCounter<StringType> result;
        std::basic_istringstream<CharType> iss(text);
        StringType word;

        while (iss >> word) {
            StringType processed = PreprocessWord(word);
            if (!processed.empty()) {
                result.Add(processed);
            }
        }
        return result;
    }

    static StringType PreprocessWord(const StringType& word) {
        // приведение к нижнему регистру
        StringType processed = word;
        std::transform(processed.begin(), processed.end(), processed.begin(),
            [](CharType c) { 
                if constexpr (std::is_same_v<CharType, wchar_t>) {
                    return std::towlower(c);
                }
                else {
                    return std::tolower(static_cast<unsigned char>(c));
                }
            });

        // Удаление пунктуации в конце слова
        while (!processed.empty()) {
            CharType last_char = processed.back();
            bool is_punct = false;

            if constexpr (std::is_same_v<CharType, wchar_t>) {
                is_punct = std::iswpunct(last_char);
            } else {
                is_punct = std::ispunct(static_cast<unsigned char>(last_char));
            }

            if (is_punct) {
                processed.pop_back();
            } else {
                break;
            }
        }

        return processed;
    }
};

template<typename StringType, typename CharType>
class LetterAnalyzer {
private:
    Analyzer<CharType> analyzer_;
public:
    LetterAnalyzer(const FrequencyCounter<StringType>& frequency_words)
        : analyzer_(TokenizeWords(frequency_words)) {}

    LetterAnalyzer(const WordAnalyzer<StringType>& word_analyzer)
        : analyzer_(TokenizeWords(word_analyzer.GetAnalyzer().GetFrequencyCounter())) {}

    const Analyzer<CharType>& GetAnalyzer() const {
        return analyzer_;
    }
private:
    static FrequencyCounter<CharType> TokenizeWords(const FrequencyCounter<StringType>& frequency_words) {
        FrequencyCounter<CharType> result;

        for (const auto& [word, count] : frequency_words.GetFrequencies()) {
            for (CharType ch : word) {
                result.Add(ch, count);
            }
        }
        return result;
    }
};

template<typename StringType, typename CharType>
class TextAnalyzerPrinter;

template<typename StringType, typename CharType>
class TextAnalyzer {
private:
    WordAnalyzer<StringType> word_analyzer_;
    LetterAnalyzer<StringType, CharType> letter_analyzer_;
public:
    TextAnalyzer(const StringType& text) : word_analyzer_(text), letter_analyzer_(LetterAnalyzer<StringType, CharType>(word_analyzer_)) {}

    const Analyzer<CharType>& GetLetterAnalyzer() const {
        return letter_analyzer_.GetAnalyzer();
    }
    const Analyzer<StringType>& GetWordAnalyzer() const {
        return word_analyzer_.GetAnalyzer();
    }

    TextAnalyzerPrinter<StringType, CharType> GetPrinter() const {
        return TextAnalyzerPrinter<StringType, CharType>(*this);
    }

    template<typename OstreamType>
    void PrintQuickReport(OstreamType& os) const {
        TextAnalyzerPrinter<StringType, CharType>(*this).PrintFullReport(os);
    }
};

template<typename StringType, typename CharType>
class TextAnalyzerPrinter {
private:
    const TextAnalyzer<StringType, CharType>& text_analyzer_;

public:
    TextAnalyzerPrinter(const TextAnalyzer<StringType, CharType>& analyzer)
        : text_analyzer_(analyzer) {}

    template<typename OstreamType>
    void PrintFullReport(OstreamType& os) const {
        PrintWordAnalysis(os);
        PrintLetterAnalysis(os);
        PrintCombinedStatistics(os);
    }

    template<typename OstreamType>
    void PrintWordAnalysis(OstreamType& os) const {
        const auto& word_analyzer = text_analyzer_.GetWordAnalyzer();
        os << "WORD ANALYSIS:\n";
        os << "Total words: " << word_analyzer.GetTotalCount() << "\n";
        os << "Unique words: " << word_analyzer.GetUniqueCount() << "\n";

        auto top_words = word_analyzer.GetTopN(10);
        os << "\nTop 10 words:\n";
        for (const auto& info : top_words) {
            os << "  " << info.data << ": " << info.count
                << " (" << std::fixed << std::setprecision(2)
                << info.percentage << "%)\n";
        }
    }

    template<typename OstreamType>
    void PrintLetterAnalysis(OstreamType& os) const {
        const auto& letter_analyzer = text_analyzer_.GetLetterAnalyzer();
        os << "LETTER ANALYSIS:\n";
        os << "Total letters: " << letter_analyzer.GetTotalCount() << "\n";
        os << "Unique letters: " << letter_analyzer.GetUniqueCount() << "\n";

        auto top_letters = letter_analyzer.GetTopN(5);
        os << "\nTop 5 letters:\n";
        for (const auto& info : top_letters) {
            os << "  '" << info.data << "': " << info.count
                << " (" << std::fixed << std::setprecision(2)
                << info.percentage << "%)\n";
        }
    }

    template<typename OstreamType>
    void PrintCombinedStatistics(OstreamType& os) const {
        const auto& word_analyzer = text_analyzer_.GetWordAnalyzer();
        const auto& letter_analyzer = text_analyzer_.GetLetterAnalyzer();

        os << "\nCOMBINED STATISTICS:\n";
        os << "Average word length: "
            << static_cast<double>(letter_analyzer.GetTotalCount())
            / word_analyzer.GetTotalCount() << "\n";
        os << "Lexical diversity: "
            << static_cast<double>(word_analyzer.GetUniqueCount())
            / word_analyzer.GetTotalCount() * 100 << "%\n";
    }
};

int main() {
    {
        std::string str = "Hello, world! It's a long string!\nAnd new line...\nAnd next...\nI'm glad to see you too.";
        TextAnalyzer<std::string, char> text_analyzer(str);
        text_analyzer.PrintQuickReport(std::cout);
    }

    {
        std::locale::global(std::locale("ru_RU.UTF-8"));
        std::wstring str = L"Также работает для русского текста!\nИ следующая строка...\nБольше слов, ещё и ещё... Работает.";
        TextAnalyzer<std::wstring, wchar_t> text_analyzer(str);
        text_analyzer.PrintQuickReport(std::wcout);
    }

}