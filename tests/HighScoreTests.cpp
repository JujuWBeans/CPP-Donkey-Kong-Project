#include "ui/GameSession.hpp"
#include "ui/HighScore.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void check(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

class TempFolder {
public:
    TempFolder() {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path = std::filesystem::temp_directory_path() / ("cpp-kong-score-tests-" + std::to_string(stamp));
        check(std::filesystem::create_directory(path), "unique save test folder");
    }
    ~TempFolder() {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }
    TempFolder(const TempFolder&) = delete;
    TempFolder& operator=(const TempFolder&) = delete;
    std::filesystem::path path;
};

void write(const std::filesystem::path& path, std::string_view contents) {
    std::ofstream file(path, std::ios::binary);
    file << contents;
    file.close();
    check(static_cast<bool>(file), "temporary input file is writable");
}

void recordsSurviveGameOverAndRestart(const std::filesystem::path& root) {
    const auto file = root / "profiles" / "high-score.txt";
    ui::HighScore record(file);
    check(record.best() == 0 && record.save() && !std::filesystem::exists(file), "missing file starts with a zero best");
    ui::GameSession run;
    run.beginBoard(BoardType::Barrels);
    run.awardCompletionBonus();
    check(record.observe(run.score()) && record.best() == 5000, "record appears immediately in memory");
    for (int life = 0; life < 3; ++life) {
        run.beginBoard(BoardType::Barrels);
        run.consume({GameplayEventType::PlayerDeathStarted});
    }
    check(run.lives() == 0 && run.score() == 5000 && record.save(), "Game Over checkpoint writes the retained score");
    ui::HighScore restarted(file);
    run.reset();
    check(run.score() == 0 && run.lives() == 3 && restarted.best() == 5000 && !restarted.observe(4999),
          "new run starts fresh while a restarted application loads the personal best");
    check(restarted.observe(9000) && restarted.save(), "newer process writes a higher record");
    check(record.observe(8000) && record.save() && record.best() == 9000 && ui::HighScore(file).best() == 9000,
          "an older process cannot overwrite a better stored record");

    ui::GameSession demo(0, true);
    for (int life = 0; life < 4; ++life) {
        demo.beginBoard(BoardType::Rivets);
        demo.awardCompletionBonus();
        demo.beginBoard(BoardType::Rivets);
        demo.consume({GameplayEventType::PlayerDeathStarted});
    }
    check(demo.score() == 20000 && demo.lives() == 3 && ui::HighScore(file).best() == 9000,
          "sandboxed Demo totals can exceed the production record without changing the stored data");
}

void invalidAndUnwritable(const std::filesystem::path& root) {
    const auto file = root / "invalid.txt";
    for (const auto data : {"", "garbage\n", "CPP-KONG-HIGHSCORE 1\n-20\n",
                            "CPP-KONG-HIGHSCORE 1\n18446744073709551616\n",
                            "CPP-KONG-HIGHSCORE 1\n20x\n", "CPP-KONG-HIGHSCORE 1\n20\nx"}) {
        write(file, data);
        check(ui::HighScore(file).best() == 0, "corrupt or out-of-range files fall back safely");
    }
    ui::HighScore recovered(file);
    check(recovered.observe(1100) && recovered.save() && ui::HighScore(file).best() == 1100,
          "a fresh record can replace malformed v1 data");
    write(file, "CPP-KONG-HIGHSCORE 2\n9999\n");
    ui::HighScore unsupported(file);
    check(unsupported.best() == 0 && unsupported.observe(1200) && !unsupported.save() && unsupported.best() == 1200,
          "unknown versions are preserved and their records do not block the in-memory score");
    write(root / "blocked", "ordinary file");
    ui::HighScore unwritable(root / "blocked" / "high-score.txt");
    check(unwritable.observe(800) && !unwritable.save() && unwritable.best() == 800,
          "filesystem failures retain the in-memory record");
    write(file, "CPP-KONG-HIGHSCORE 1\r\n18446744073709551615\r\n");
    check(ui::HighScore(file).best() == std::numeric_limits<std::uint64_t>::max(),
          "large valid values and CRLF are accepted on every platform");
}
}

int main() {
    try {
        TempFolder folder;
        recordsSurviveGameOverAndRestart(folder.path);
        invalidAndUnwritable(folder.path);
        std::cout << "Validated personal best, save/reload, failures and Demo isolation.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
