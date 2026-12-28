#include "Arcspan/FileSystem.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>

namespace
{
    namespace fs = std::filesystem;
    using Arcspan::File;
    using Arcspan::FileSystem;
    using Mode = File::Mode;
    using Origin = File::SeekOrigin;

    constexpr std::array data{std::byte{0}, std::byte{0x0D}, std::byte{0x0A}, std::byte{0xFF}};

    static_assert(!std::is_copy_constructible_v<File>);
    static_assert(std::is_nothrow_move_constructible_v<File>);
    static_assert(std::is_nothrow_move_assignable_v<File>);

    void Check(bool passed, std::string_view message,
               std::source_location location = std::source_location::current())
    {
        if (!passed)
        {
            throw std::runtime_error(std::format("{}:{}: {}", location.file_name(), location.line(), message));
        }
    }

    template<class Error>
    void ExpectError(auto action, std::source_location location = std::source_location::current())
    {
        try
        {
            action();
        }
        catch (const Error&)
        {
            return;
        }
        Check(false, "Expected an exception", location);
    }

    class TemporaryDirectory
    {
    public:
        TemporaryDirectory()
        {
            const auto parent = fs::temp_directory_path();
            const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
            for (int attempt = 0; attempt < 8; ++attempt)
            {
                path = parent / std::format("arc-fs-{}-{}", stamp, attempt);
                if (fs::create_directory(path))
                {
                    return;
                }
            }
            throw std::runtime_error("Could not reserve a temporary file-system test directory");
        }

        TemporaryDirectory(const TemporaryDirectory&) = delete;
        TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

        ~TemporaryDirectory()
        {
            std::error_code error;
            fs::remove_all(path, error);
        }

        const fs::path& Path() const { return path; }

    private:
        fs::path path;
    };

    void WriteFixture(const fs::path& path)
    {
        File::Open(path, Mode::Write).Write(data);
    }

    void CloseUnopened(const fs::path&)
    {
        File file;
        file.Close();
        Check(!file.IsOpen(), "Closing a default file is safe");
    }

    void CloseTwice(const fs::path& root)
    {
        auto file = File::Open(root / "file.bin", Mode::Write);
        file.Close();
        file.Close();
        Check(!file.IsOpen(), "Repeated close leaves the file closed");
    }

    void RejectEmptyBase(const fs::path&)
    {
        ExpectError<std::invalid_argument>([] { const FileSystem files(fs::path{}); });
    }

    void LongBaseDirectory(const fs::path& root)
    {
        const auto directory = root / std::string(140, 'd');
        fs::create_directory(directory);
        const FileSystem files(directory);
        files.Open("file.bin", Mode::Write).Close();
        Check(fs::exists(directory / "file.bin"), "Base path can exceed PA4's 128-character buffer");
    }

    void GetBaseDirectory(const fs::path& root)
    {
        const FileSystem files(root);
        Check(files.GetBaseDirectory() == fs::absolute(root), "Returns the instance's absolute base directory");
    }

    void DefaultFileIsClosed(const fs::path&)
    {
        const File file;
        Check(!file.IsOpen(), "Default file has no handle");
    }

    void OpenFileIsValid(const fs::path& root)
    {
        const auto file = File::Open(root / "file.bin", Mode::Write);
        Check(file.IsOpen(), "Open returns a valid file");
    }

    void OpenDirectPath(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        Check(File::Open(path, Mode::Read).IsOpen(), "A direct path opens without a base directory");
    }

    void DestructorReleasesFile(const fs::path& root)
    {
        const auto path = root / "file.bin";
        {
            auto file = File::Open(path, Mode::Write);
            file.Write(data);
        }
        Check(File::Open(path, Mode::Write).IsOpen(), "A writable file can reopen after destruction");
    }

    void RejectInvalidFileName(const fs::path& root)
    {
        ExpectError<std::invalid_argument>([] { (void)File::Open({}, Mode::Read); });
        const auto invalid = root / std::wstring(L"file\0name", 9);
        ExpectError<std::invalid_argument>([&] { (void)File::Open(invalid, Mode::Write); });
    }

    void ReadMissingFileFails(const fs::path& root)
    {
        const auto path = root / "missing.bin";
        ExpectError<fs::filesystem_error>([&] { (void)File::Open(path, Mode::Read); });
        Check(!fs::exists(path), "Reading a missing file does not create it");
    }

    void OpenRelativeToBase(const fs::path& root)
    {
        fs::create_directory(root / "assets");
        const FileSystem files(root);
        files.Open("assets/file.bin", Mode::Write).Write(data);
        Check(fs::file_size(root / "assets/file.bin") == data.size(), "Relative path resolves under the base");
    }

    void IndependentBaseDirectories(const fs::path& root)
    {
        fs::create_directory(root / "one");
        fs::create_directory(root / "two");
        const FileSystem first(root / "one");
        const FileSystem second(root / "two");
        first.Open("same.bin", Mode::Write).Write(data);
        second.Open("same.bin", Mode::Write).Write(std::span{data}.first(1));
        Check(fs::file_size(root / "one/same.bin") == data.size(), "First file system retained its base");
        Check(fs::file_size(root / "two/same.bin") == 1, "Second file system used its own base");
    }

    void MissingBaseDirectoryFails(const fs::path& root)
    {
        const FileSystem files(root / "missing");
        ExpectError<fs::filesystem_error>([&] { (void)files.Open("file.bin", Mode::Write); });
    }

    void RejectRootedPathAtBase(const fs::path& root)
    {
        const FileSystem files(root);
        ExpectError<std::invalid_argument>([&] { (void)files.Open(root / "file.bin", Mode::Read); });
        ExpectError<std::invalid_argument>([&] { (void)files.Open(L"C:file.bin", Mode::Read); });
    }

    void RejectRootedPathAfterNormalization(const fs::path& root)
    {
        const FileSystem files(root);
        const fs::path path = L"assets/../C:/file.bin";
        Check(!path.has_root_path(), "The input path starts as relative");
        Check(path.lexically_normal().has_root_path(), "Normalization produces a rooted path");
        ExpectError<std::invalid_argument>([&] { (void)files.Open(path, Mode::Read); });
    }

    void RejectDotDrivePathAfterNormalization(const fs::path& root)
    {
        const FileSystem files(root);
        const fs::path path = L"./C:/file.bin";
        Check(!path.has_root_path(), "The dot-prefixed path starts as relative");
        Check(path.lexically_normal().has_root_path(), "Dot normalization produces a rooted path");
        ExpectError<std::invalid_argument>([&] { (void)files.Open(path, Mode::Read); });
    }

    void RejectBackslashRootedPathAfterNormalization(const fs::path& root)
    {
        const FileSystem files(root);
        const fs::path path = L"assets\\..\\C:\\file.bin";
        Check(!path.has_root_path(), "The backslash path starts as relative");
        Check(path.lexically_normal().has_root_path(), "Backslash normalization produces a rooted path");
        ExpectError<std::invalid_argument>([&] { (void)files.Open(path, Mode::Read); });
    }

    void RejectDriveRelativePathAfterNormalization(const fs::path& root)
    {
        const FileSystem files(root);
        const fs::path path = L"assets/../C:file.bin";
        Check(!path.has_root_path(), "The drive-relative path starts as relative");
        Check(path.lexically_normal().has_root_path(), "Normalization produces a drive-qualified path");
        ExpectError<std::invalid_argument>([&] { (void)files.Open(path, Mode::Read); });
    }

    void RejectParentTraversal(const fs::path& root)
    {
        const FileSystem files(root / "base");
        ExpectError<std::invalid_argument>([&] { (void)files.Open("../file.bin", Mode::Write); });
    }

    void RejectNestedParentTraversal(const fs::path& root)
    {
        const FileSystem files(root / "base");
        ExpectError<std::invalid_argument>([&] { (void)files.Open("assets/../../file.bin", Mode::Write); });
    }

    void RejectBackslashParentTraversal(const fs::path& root)
    {
        const FileSystem files(root / "base");
        ExpectError<std::invalid_argument>([&] { (void)files.Open(L"assets\\..\\..\\file.bin", Mode::Write); });
    }

    void AllowInternalParentTraversal(const fs::path& root)
    {
        const auto base = root / "base";
        fs::create_directory(base);
        const FileSystem files(base);
        files.Open("assets/../file.bin", Mode::Write).Write(data);
        Check(fs::file_size(base / "file.bin") == data.size(), "Internal parent traversal stays within the base");
    }

    void AllowNestedRelativePath(const fs::path& root)
    {
        const auto base = root / "base";
        fs::create_directories(base / "assets" / "models");
        const FileSystem files(base);
        files.Open("assets/models/player.bin", Mode::Write).Write(data);
        Check(fs::file_size(base / "assets/models/player.bin") == data.size(), "Nested relative paths remain supported");
    }

    void RejectTraversalDoesNotModifyOutsideFile(const fs::path& root)
    {
        const auto base = root / "base";
        const auto outside = root / "outside.bin";
        fs::create_directory(base);
        WriteFixture(outside);
        const FileSystem files(base);
        ExpectError<std::invalid_argument>([&] { (void)files.Open("../outside.bin", Mode::Write); });
        Check(fs::file_size(outside) == data.size(), "Rejected traversal does not truncate an outside file");
    }

    void RejectEmbeddedNullInBase(const fs::path& root)
    {
        const auto invalid = root / std::wstring(L"base\0name", 9);
        ExpectError<std::invalid_argument>([&] { const FileSystem files(invalid); });
    }

    void RejectEmptyRelativePath(const fs::path& root)
    {
        const FileSystem files(root);
        ExpectError<std::invalid_argument>([&] { (void)files.Open({}, Mode::Read); });
    }

    void BaseWithoutTrailingSeparator(const fs::path& root)
    {
        const FileSystem files(root);
        files.Open("file.bin", Mode::Write).Write(data);
        Check(fs::exists(root / "file.bin"), "The caller does not supply a trailing separator");
    }

    void WriteToReadOnlyFails(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        auto file = File::Open(path, Mode::Read);
        ExpectError<std::system_error>([&] { file.Write(data); });
        Check(file.Tell() == 0, "A failed write does not consume input bytes");
    }

    void EmptyWrite(const fs::path& root)
    {
        const auto path = root / "file.bin";
        auto file = File::Open(path, Mode::Write);
        file.Write({});
        Check(file.Tell() == 0, "An empty write leaves the position intact");
        Check(fs::file_size(path) == 0, "An empty write leaves the file empty");
    }

    void ClosedHandleCannotReadReopenedFile(const fs::path& root)
    {
        const auto path = root / "other.bin";
        WriteFixture(path);
        auto old = File::Open(root / "closed.bin", Mode::Write);
        old.Close();
        auto active = File::Open(path, Mode::Read);
        std::array<std::byte, data.size()> bytes{};
        ExpectError<std::system_error>([&] { (void)old.Read(bytes); });
        Check(active.Tell() == 0, "The closed object cannot consume bytes from the new file");
        active.ReadExact(bytes);
        Check(bytes == data, "The new file can still be read");
    }

    void EmptyRead(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        auto file = File::Open(path, Mode::Read);
        Check(file.Read({}) == 0 && file.Tell() == 0, "An empty read returns zero and preserves the position");
    }

    void FlushClosedFileFails(const fs::path&)
    {
        File file;
        ExpectError<std::system_error>([&] { file.Flush(); });
    }

    void SeekClosedFileFails(const fs::path&)
    {
        File file;
        ExpectError<std::system_error>([&] { (void)file.Seek(0); });
    }

    void TellClosedFileFails(const fs::path&)
    {
        const File file;
        ExpectError<std::system_error>([&] { (void)file.Tell(); });
    }

    void WriteTruncatesFile(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        File::Open(path, Mode::Write).Write(std::span{data}.first(1));
        Check(fs::file_size(path) == 1, "Opening for write truncates existing data");
    }

    void ExactRoundTrip(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        std::array<std::byte, data.size()> bytes{};
        File::Open(path, Mode::Read).ReadExact(bytes);
        Check(bytes == data, "Binary read and write preserve every byte");
    }

    void IndependentReadPositions(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        auto first = File::Open(path, Mode::Read);
        const auto second = File::Open(path, Mode::Read);
        Check(first.Seek(2) == 2 && second.Tell() == 0, "Open files have independent positions");
    }

    void ReadAfterFlush(const fs::path& root)
    {
        auto file = File::Open(root / "file.bin", Mode::ReadWrite);
        file.Write(data);
        file.Flush();
        Check(file.Tell() == data.size(), "Flush preserves the file position");
        Check(file.Seek(0) == 0, "Rewind the flushed file");
        std::array<std::byte, data.size()> bytes{};
        file.ReadExact(bytes);
        Check(bytes == data, "Read data back from the flushed file");
    }

    void SeekFromEveryOrigin(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        auto file = File::Open(path, Mode::Read);
        Check(file.Seek(1) == 1, "Seek from beginning");
        Check(file.Seek(1, Origin::Current) == 2, "Seek relative to the current position");
        Check(file.Seek(-1, Origin::End) == data.size() - 1, "Seek backward from the end");
        ExpectError<std::system_error>([&] { (void)file.Seek(-1); });
    }

    void RejectNegativeAbsoluteSeek(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        auto file = File::Open(path, Mode::Read);
        (void)file.Seek(2);
        try
        {
            (void)file.Seek(-1);
            Check(false, "Negative absolute seeks must fail");
        }
        catch (const std::system_error& error)
        {
            Check(error.code() == std::make_error_code(std::errc::invalid_argument),
                  "Negative absolute seeks report invalid_argument");
        }
    }

    void AllowNegativeRelativeAndEndSeeks(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        auto file = File::Open(path, Mode::Read);
        (void)file.Seek(3);
        Check(file.Seek(-2, Origin::Current) == 1, "Negative current seek remains supported");
        Check(file.Seek(-1, Origin::End) == data.size() - 1, "Negative end seek remains supported");
    }

    void FailedAbsoluteSeekPreservesPosition(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        auto file = File::Open(path, Mode::Read);
        (void)file.Seek(2);
        ExpectError<std::system_error>([&] { (void)file.Seek(-1, Origin::Begin); });
        Check(file.Tell() == 2, "A failed absolute seek preserves the current position");
    }

    void TellTracksReadAndWrite(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        auto file = File::Open(path, Mode::ReadWrite);
        Check(file.Tell() == 0 && fs::file_size(path) == data.size(), "ReadWrite keeps the existing file");
        std::array<std::byte, 1> bytes{};
        file.ReadExact(bytes);
        Check(file.Tell() == 1, "Reading advances the position");
        file.Write(std::span{data}.first(2));
        Check(file.Tell() == 3, "Writing advances the position");
    }

    void ReadReportsShortCountAtEof(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        auto file = File::Open(path, Mode::Read);
        std::array<std::byte, data.size() + 2> bytes{};
        Check(file.Read(bytes) == data.size(), "Short read reports actual bytes");
        Check(std::ranges::equal(data, std::span{bytes}.first(data.size())), "Short read keeps the bytes it found");
        Check(bytes.back() == std::byte{0} && file.Read(bytes) == 0, "EOF leaves the remaining bytes alone");
    }

    void ExactReadFailsAtEof(const fs::path& root)
    {
        const auto path = root / "file.bin";
        WriteFixture(path);
        auto file = File::Open(path, Mode::Read);
        std::array<std::byte, data.size() + 1> bytes{};
        ExpectError<std::runtime_error>([&] { file.ReadExact(bytes); });
        Check(file.Tell() == data.size(), "ReadExact advanced through the available data");
        Check(std::ranges::equal(data, std::span{bytes}.first(data.size())), "The available bytes were copied");
    }

    void MoveTransfersOwnership(const fs::path& root)
    {
        const auto firstPath = root / "one.bin";
        auto original = File::Open(firstPath, Mode::Write);
        auto moved = std::move(original);
        const auto secondPath = root / "two.bin";
        auto target = File::Open(secondPath, Mode::Write);
        target = std::move(moved);
        Check(!original.IsOpen() && !moved.IsOpen() && target.IsOpen(), "Only the moved-to file owns the handle");
        Check(File::Open(secondPath, Mode::Write).IsOpen(), "Move assignment releases the target's old handle");
        target.Write(data);
        Check(fs::file_size(firstPath) == data.size(), "The moved file still points to the original file");
    }

    void UnicodePathRoundTrip(const fs::path& root)
    {
        const auto directory = root / L"\u8CC7\u6599";
        fs::create_directory(directory);
        const FileSystem files(directory);
        const fs::path filename = L"\u2603.bin";
        files.Open(filename, Mode::Write).Write(data);
        std::array<std::byte, data.size()> bytes{};
        files.Open(filename, Mode::Read).ReadExact(bytes);
        Check(bytes == data, "Unicode directory and file names round-trip");
    }

    void SeekBeyondFourGiB(const fs::path& root)
    {
        const auto path = root / "file.bin";
        auto file = File::Open(path, Mode::ReadWrite);
        constexpr std::int64_t offset = (std::int64_t{1} << 32) + 17;
        Check(file.Seek(offset) == static_cast<std::uint64_t>(offset), "Seek preserves a position larger than 32 bits");
        Check(file.Tell() == static_cast<std::uint64_t>(offset), "Tell preserves the 64-bit position");
        Check(fs::file_size(path) == 0, "Seeking alone does not grow the file");
    }

    struct TestCase
    {
        std::string_view name;
        void (*run)(const fs::path&);
    };

    constexpr TestCase cases[] = {
        {"CloseUnopened", CloseUnopened},
        {"CloseTwice", CloseTwice},
        {"RejectEmptyBase", RejectEmptyBase},
        {"LongBaseDirectory", LongBaseDirectory},
        {"GetBaseDirectory", GetBaseDirectory},
        {"DefaultFileIsClosed", DefaultFileIsClosed},
        {"OpenFileIsValid", OpenFileIsValid},
        {"OpenDirectPath", OpenDirectPath},
        {"DestructorReleasesFile", DestructorReleasesFile},
        {"RejectInvalidFileName", RejectInvalidFileName},
        {"ReadMissingFileFails", ReadMissingFileFails},
        {"OpenRelativeToBase", OpenRelativeToBase},
        {"IndependentBaseDirectories", IndependentBaseDirectories},
        {"MissingBaseDirectoryFails", MissingBaseDirectoryFails},
        {"RejectRootedPathAtBase", RejectRootedPathAtBase},
        {"RejectRootedPathAfterNormalization", RejectRootedPathAfterNormalization},
        {"RejectDotDrivePathAfterNormalization", RejectDotDrivePathAfterNormalization},
        {"RejectBackslashRootedPathAfterNormalization", RejectBackslashRootedPathAfterNormalization},
        {"RejectDriveRelativePathAfterNormalization", RejectDriveRelativePathAfterNormalization},
        {"RejectParentTraversal", RejectParentTraversal},
        {"RejectNestedParentTraversal", RejectNestedParentTraversal},
        {"RejectBackslashParentTraversal", RejectBackslashParentTraversal},
        {"AllowInternalParentTraversal", AllowInternalParentTraversal},
        {"AllowNestedRelativePath", AllowNestedRelativePath},
        {"RejectTraversalDoesNotModifyOutsideFile", RejectTraversalDoesNotModifyOutsideFile},
        {"RejectEmbeddedNullInBase", RejectEmbeddedNullInBase},
        {"RejectEmptyRelativePath", RejectEmptyRelativePath},
        {"BaseWithoutTrailingSeparator", BaseWithoutTrailingSeparator},
        {"WriteToReadOnlyFails", WriteToReadOnlyFails},
        {"EmptyWrite", EmptyWrite},
        {"ClosedHandleCannotReadReopenedFile", ClosedHandleCannotReadReopenedFile},
        {"EmptyRead", EmptyRead},
        {"FlushClosedFileFails", FlushClosedFileFails},
        {"SeekClosedFileFails", SeekClosedFileFails},
        {"TellClosedFileFails", TellClosedFileFails},
        {"WriteTruncatesFile", WriteTruncatesFile},
        {"ExactRoundTrip", ExactRoundTrip},
        {"IndependentReadPositions", IndependentReadPositions},
        {"ReadAfterFlush", ReadAfterFlush},
        {"SeekFromEveryOrigin", SeekFromEveryOrigin},
        {"RejectNegativeAbsoluteSeek", RejectNegativeAbsoluteSeek},
        {"AllowNegativeRelativeAndEndSeeks", AllowNegativeRelativeAndEndSeeks},
        {"FailedAbsoluteSeekPreservesPosition", FailedAbsoluteSeekPreservesPosition},
        {"TellTracksReadAndWrite", TellTracksReadAndWrite},
        {"ReadReportsShortCountAtEof", ReadReportsShortCountAtEof},
        {"ExactReadFailsAtEof", ExactReadFailsAtEof},
        {"MoveTransfersOwnership", MoveTransfersOwnership},
        {"UnicodePathRoundTrip", UnicodePathRoundTrip},
        {"SeekBeyondFourGiB", SeekBeyondFourGiB},
    };
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cerr << "Usage: ArcspanFileSystemTests <case-name>\n";
        return EXIT_FAILURE;
    }

    const auto test = std::ranges::find(cases, std::string_view(argv[1]), &TestCase::name);
    if (test == std::end(cases))
    {
        std::cerr << "Unknown file-system case: " << argv[1] << '\n';
        return EXIT_FAILURE;
    }

    try
    {
        const TemporaryDirectory directory;
        test->run(directory.Path());
        return EXIT_SUCCESS;
    }
    catch (const std::exception& error)
    {
        std::cerr << test->name << ": " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
