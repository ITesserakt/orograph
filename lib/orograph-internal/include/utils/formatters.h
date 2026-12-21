#ifndef OROGRAPH_FORMATTERS_H
#define OROGRAPH_FORMATTERS_H

// Source - https://stackoverflow.com/a/78956670
// Posted by Benjamin Jähn
// Retrieved 2026-12-10, License - CC BY-SA 4.0

#include <Eigen/Eigen>
#include <format>
#include <iostream>

namespace orograph {
namespace fmt {
template <typename EigenExprTypeT>
concept EigenTypeMatExpr = requires(const EigenExprTypeT t) {
    std::remove_cvref_t<EigenExprTypeT>::RowsAtCompileTime;
    std::remove_cvref_t<EigenExprTypeT>::ColsAtCompileTime;
    typename std::remove_cvref_t<EigenExprTypeT>::Scalar;
    { t.size() } -> std::same_as<Eigen::Index>;
    { t.rows() } -> std::same_as<Eigen::Index>;
    { t.cols() } -> std::same_as<Eigen::Index>;
};

enum class EigenCustomFormats {
    Default,             //
    CleanFormat,         // cf
    HeavyFormat,         // hf
    SingleLineFormat,    // slf
    HighPrecisionFormat, // hpf
    DebuggingFormat      // df
};

static const auto defaultFormat = Eigen::IOFormat();
static const auto cleanFormat = Eigen::IOFormat(4, 0, ", ", "\n", "[", "]");
static const auto heavyFormat = Eigen::IOFormat(Eigen::FullPrecision, 0, ", ", ";\n", "[", "]", "[", "]");
static const auto singleLineFormat =
    Eigen::IOFormat(Eigen::StreamPrecision, Eigen::DontAlignCols, ", ", ", ", "", "", "", "");
static const auto highPrecisionFormat =
    Eigen::IOFormat(Eigen::FullPrecision, Eigen::DontAlignCols, " ", "\n", "", "", "", "");
static const auto debuggingFormat =
    Eigen::IOFormat(Eigen::FullPrecision, Eigen::DontAlignCols, " ", "\n", "", "", "\n", "");

template <typename T>
concept StreamFormattable = requires(T&& t, std::ostream& os) {
    { os << std::forward<T>(t) } -> std::same_as<std::ostream&>;
};

template <typename T>
concept FmtFormattable =
    requires(T&& t, std::formatter<std::remove_cvref_t<T>> fmt, const std::formatter<std::remove_cvref_t<T>> cfmt,
             std::format_parse_context pc, std::format_context fc) {
        requires std::semiregular<std::formatter<std::remove_cvref_t<T>>>;
        { fmt.parse(pc) } -> std::same_as<typename decltype(pc)::iterator>;
        { cfmt.format(t, fc) } -> std::same_as<typename decltype(fc)::iterator>;
    };

template <StreamFormattable T, StreamFormattable... Manipulators> struct ostream_formatter_wrapper {
    std::tuple<Manipulators&&...> manipulators;
    const T& ref;
};

template <StreamFormattable T> ostream_formatter_wrapper<T> streamed(const T& value) {
    return {.manipulators = {}, .ref = value};
}
template <StreamFormattable T, StreamFormattable... Manipulators>
ostream_formatter_wrapper<T, Manipulators...> streamed(const T& value, Manipulators&&... manipulators) {
    return {.manipulators = std::forward_as_tuple(manipulators...), .ref = value};
}

class [[nodiscard]] sink {
  public:
    template <typename T> sink(T& ctx) : _state(Start) {
        _ptr = static_cast<void*>(&ctx);
        _vformat_to = [](void* ptr, std::string_view fmt, std::format_args args) {
            T& ctx = *static_cast<T*>(ptr);
            std::vformat_to(ctx.out(), fmt, args);
        };
    }

    sink(const sink& other) = delete;
    sink(sink&& other) noexcept = delete;
    sink& operator=(const sink& other) = delete;
    sink& operator=(sink&& other) noexcept = delete;

    sink& name(std::string_view name) {
        if (_state != Start)
            throw std::runtime_error{err};

        _state = Name;
        vformat_to("{} {{ ", name);
        return *this;
    }

    template <typename T> sink& field(std::string_view name, const T& value, std::format_string<const T&> fmt = "{}") {
        if (_state == Name)
            _state = Fields;
        else if (_state == Fields)
            vformat_to(", ");
        else
            throw std::runtime_error{err};

        vformat_to("{}: ", name);
        vformat_to(fmt, value);
        return *this;
    }

    ~sink() { vformat_to(" }}"); }

  private:
    constexpr static auto err{"When using debug formatter, you must set structure name first and once"};
    enum { Start, Name, Fields } _state;
    void* _ptr;
    void (*_vformat_to)(void*, std::string_view, std::format_args);

    template <typename... Args> void vformat_to(std::format_string<Args...> fmt, Args&&... args) {
        _vformat_to(_ptr, fmt.get(), std::make_format_args(args...));
    }
};

template <typename T> struct debug_formatter : std::formatter<std::string_view> {
    debug_formatter() = default;
    virtual sink& format(const T& value, sink& sink) const = 0;
    virtual ~debug_formatter() = default;
};
} // namespace fmt


#define DEBUG_FMT(type)                                                                                                \
    template <> struct std::formatter<type> : orograph::fmt::debug_formatter<type> {                                   \
        orograph::fmt::sink& format(const type& value, orograph::fmt::sink& ctx) const override;                       \
                                                                                                                       \
        auto format(const type& value, auto& ctx) const {                                                              \
            orograph::fmt::sink s{ctx};                                                                                \
            format(value, s);                                                                                          \
            return ctx.out();                                                                                          \
        }                                                                                                              \
    };                                                                                                                 \
    static_assert(orograph::fmt::FmtFormattable<type>);                                                                \
    inline orograph::fmt::sink& std::formatter<type>::format(const type& value, orograph::fmt::sink& ctx) const

namespace io {
template <typename... Args> std::ostream& fprint(std::ostream& os, std::format_string<Args...> fmt, Args&&... args) {
    std::format_to(std::ostreambuf_iterator{os}, fmt, std::forward<Args>(args)...);
    return os;
}

template <typename... Args>
std::ostream& fprintln(std::ostream& os, std::format_string<Args...> fmt = "", Args&&... args) {
    std::format_to(std::ostreambuf_iterator{os}, fmt, std::forward<Args>(args)...);
    return os << std::endl;
}

template <typename... Args> void print(std::format_string<Args...> fmt, Args&&... args) {
    fprint(std::cout, fmt, std::forward<Args>(args)...);
}

template <typename... Args> void println(std::format_string<Args...> fmt = "", Args&&... args) {
    fprintln(std::cout, fmt, std::forward<Args>(args)...);
}

template <typename... Args> void eprint(std::format_string<Args...> fmt, Args&&... args) {
    fprint(std::cerr, fmt, std::forward<Args>(args)...);
}

template <typename... Args> void eprintln(std::format_string<Args...> fmt = "", Args&&... args) {
    fprintln(std::cerr, fmt, std::forward<Args>(args)...);
}
} // namespace io
} // namespace orograph

template <orograph::fmt::EigenTypeMatExpr MatT> struct std::formatter<MatT> {
    constexpr auto parse(format_parse_context& ctx) {
        using namespace orograph::fmt;

        const std::string_view fmt(ctx.begin(), ctx.end());
        if (fmt.starts_with("cf"))
            _format = EigenCustomFormats::CleanFormat;
        if (fmt.starts_with("hf"))
            _format = EigenCustomFormats::HeavyFormat;
        if (fmt.starts_with("slf"))
            _format = EigenCustomFormats::SingleLineFormat;
        if (fmt.starts_with("hpf"))
            _format = EigenCustomFormats::HighPrecisionFormat;
        if (fmt.starts_with("df"))
            _format = EigenCustomFormats::DebuggingFormat;
        return ctx.begin() + fmt.find_first_of('}');
    }

    // Format the type for output
    template <typename FormatContext> auto format(const MatT& m, FormatContext& ctx) const {
        using namespace orograph::fmt;

        switch (_format) {
        case EigenCustomFormats::CleanFormat:
            return std::format_to(ctx.out(), "{}", streamed(m.format(cleanFormat), std::fixed));
        case EigenCustomFormats::HeavyFormat:
            return std::format_to(ctx.out(), "{}", streamed(m.format(heavyFormat), std::fixed));
        case EigenCustomFormats::SingleLineFormat:
            return std::format_to(ctx.out(), "{}", streamed(m.format(singleLineFormat), std::fixed));
        case EigenCustomFormats::HighPrecisionFormat:
            return std::format_to(ctx.out(), "{}", streamed(m.format(highPrecisionFormat), std::fixed));
        case EigenCustomFormats::DebuggingFormat:
            return std::format_to(ctx.out(), "{}", streamed(m.format(debuggingFormat), std::fixed));
        default:
            return std::format_to(ctx.out(), "{}", streamed(m.format(defaultFormat), std::fixed));
        }
    }

  private:
    orograph::fmt::EigenCustomFormats _format{orograph::fmt::EigenCustomFormats::Default};
};

template <orograph::fmt::StreamFormattable T, typename... Manipulators>
struct std::formatter<orograph::fmt::ostream_formatter_wrapper<T, Manipulators...>> : std::formatter<std::string_view> {
    auto format(const orograph::fmt::ostream_formatter_wrapper<T, Manipulators...>& wrapper, auto& ctx) const {
        std::ostringstream oss;
        std::apply([&oss](Manipulators&&... mp) { (void)(oss << ... << mp); }, wrapper.manipulators);
        oss << wrapper.ref;
        return std::format_to(ctx.out(), "{}", oss.view());
    }
};

static_assert(orograph::fmt::FmtFormattable<orograph::fmt::ostream_formatter_wrapper<int>>);
#endif // OROGRAPH_FORMATTERS_H
