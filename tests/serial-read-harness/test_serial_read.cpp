#include <iostream>
#include <string>

#include "shim.hpp"

// Include both Arduino sketches verbatim inside dedicated namespaces so their
// shared top-level symbols (redPin, delayTime, inputTimeoutMs, lineTimeoutMs,
// setup, loop) do not collide in one host test binary.
namespace string_read_sketch {
#include "../../stringRead/stringRead.ino"
}  // namespace string_read_sketch

namespace serial_monitor_input_sketch {
#include "../../serialMonitorInput/serialMonitorInput.ino"
}  // namespace serial_monitor_input_sketch

namespace {

int g_pass = 0;
int g_fail = 0;

struct TestContext {
  const char* name;
  bool failed = false;

  void check(bool condition, const std::string& detail) {
    if (!condition) {
      if (!failed) {
        std::cerr << "FAIL: " << name << "\n";
        failed = true;
      }
      std::cerr << "  assertion failed: " << detail << "\n";
    }
  }
};

template <typename Fn>
void runTest(const char* name, Fn&& fn) {
  arduino_shim::reset();
  string_read_sketch::myColour = "";
  serial_monitor_input_sketch::myNumber = 0;

  TestContext ctx{name, false};
  fn(ctx);
  if (ctx.failed) {
    ++g_fail;
  } else {
    std::cout << "PASS: " << name << "\n";
    ++g_pass;
  }
}

// --- readColourInput() tests (stringRead/stringRead.ino) ---

void testReadColourNoBytesTimeout(TestContext& t) {
  String out = string_read_sketch::readColourInput();
  t.check(out == "", "expected empty string on input timeout, got \"" + out.str() + "\"");
  t.check(Serial.logContains("No serial input detected, re-prompting..."),
          "expected re-prompt message in log, got: " + Serial.log());
  t.check(millis() > static_cast<unsigned long>(string_read_sketch::inputTimeoutMs),
          "expected simulated clock to exceed inputTimeoutMs");
}

void testReadColourPartialLineTimeout(TestContext& t) {
  Serial.scheduleByte(100, 'r');
  Serial.scheduleByte(120, 'e');
  // No trailing newline arrives within lineTimeoutMs (2000 ms).
  String out = string_read_sketch::readColourInput();
  t.check(out == "", "expected empty string on partial line timeout, got \"" + out.str() + "\"");
  t.check(Serial.logContains("Line incomplete (timed out waiting for newline), re-prompting..."),
          "expected Line incomplete message in log, got: " + Serial.log());
}

void testReadColourHappyPathCrlfWhitespace(TestContext& t) {
  Serial.scheduleBytes(50, " red\r\n", 10);
  String out = string_read_sketch::readColourInput();
  t.check(out == "red", "expected \"red\", got \"" + out.str() + "\"");
  t.check(Serial.log().empty(), "expected no error log on happy path, got: " + Serial.log());
}

void testReadColourHappyPathNewlineBefore2s(TestContext& t) {
  // First byte at 100 ms, remaining bytes spaced so '\n' arrives at 1800 ms
  // (1700 ms after the first byte, strictly before the 2000 ms line timeout).
  Serial.scheduleByte(100, 'g');
  Serial.scheduleByte(500, 'r');
  Serial.scheduleByte(900, 'e');
  Serial.scheduleByte(1300, 'e');
  Serial.scheduleByte(1600, 'n');
  Serial.scheduleByte(1800, '\n');

  String out = string_read_sketch::readColourInput();
  t.check(out == "green", "expected \"green\", got \"" + out.str() + "\"");
  t.check(Serial.log().empty(), "expected no error log on happy path, got: " + Serial.log());
}

void testReadColourCaseFoldingAndTrailingSpaces(TestContext& t) {
  Serial.scheduleBytes(20, "  BlUe  \r\n", 5);
  String out = string_read_sketch::readColourInput();
  t.check(out == "blue", "expected \"blue\", got \"" + out.str() + "\"");
  t.check(Serial.log().empty(), "expected no error log on happy path, got: " + Serial.log());
}

void testReadColourNewlineAfter2sTimesOut(TestContext& t) {
  // First byte at 100 ms; newline arrives at 2500 ms (2400 ms later > 2000 ms).
  Serial.scheduleByte(100, 'r');
  Serial.scheduleByte(200, 'e');
  Serial.scheduleByte(300, 'd');
  Serial.scheduleByte(2500, '\n');

  String out = string_read_sketch::readColourInput();
  t.check(out == "", "expected empty string when newline arrives after lineTimeoutMs");
  t.check(Serial.logContains("Line incomplete"),
          "expected Line incomplete message in log, got: " + Serial.log());
}

// --- readBlinkCount() tests (serialMonitorInput/serialMonitorInput.ino) ---

void testReadBlinkCountNoBytesTimeout(TestContext& t) {
  serial_monitor_input_sketch::myNumber = -1;
  bool ok = serial_monitor_input_sketch::readBlinkCount();
  t.check(!ok, "expected false when no bytes arrive");
  t.check(serial_monitor_input_sketch::myNumber == -1,
          "expected myNumber to remain unchanged on timeout");
  t.check(millis() > static_cast<unsigned long>(serial_monitor_input_sketch::inputTimeoutMs),
          "expected simulated clock to exceed inputTimeoutMs");
}

void testReadBlinkCountPartialLineTimeout(TestContext& t) {
  serial_monitor_input_sketch::myNumber = -1;
  Serial.scheduleByte(50, '4');
  Serial.scheduleByte(80, '2');
  // No newline arrives within lineTimeoutMs (2000 ms).
  bool ok = serial_monitor_input_sketch::readBlinkCount();
  t.check(!ok, "expected false on partial line timeout");
  t.check(serial_monitor_input_sketch::myNumber == -1,
          "expected myNumber to remain unchanged on partial line");
  t.check(Serial.logContains("Line incomplete (timed out waiting for newline), re-prompting..."),
          "expected Line incomplete message in log, got: " + Serial.log());
}

void testReadBlinkCountValidNumber(TestContext& t) {
  Serial.scheduleBytes(30, "42\n", 10);
  bool ok = serial_monitor_input_sketch::readBlinkCount();
  t.check(ok, "expected true for \"42\\n\"");
  t.check(serial_monitor_input_sketch::myNumber == 42,
          "expected myNumber == 42, got " +
              std::to_string(serial_monitor_input_sketch::myNumber));
  t.check(Serial.log().empty(), "expected empty log on valid input, got: " + Serial.log());
}

void testReadBlinkCountNonNumeric(TestContext& t) {
  serial_monitor_input_sketch::myNumber = -1;
  Serial.scheduleBytes(30, "abc\n", 10);
  bool ok = serial_monitor_input_sketch::readBlinkCount();
  t.check(!ok, "expected false for non-numeric \"abc\\n\"");
  t.check(serial_monitor_input_sketch::myNumber == -1,
          "expected myNumber to remain unchanged on non-numeric input");
}

void testReadBlinkCountOutOfRange(TestContext& t) {
  serial_monitor_input_sketch::myNumber = -1;
  Serial.scheduleBytes(30, "200\n", 10);
  bool ok = serial_monitor_input_sketch::readBlinkCount();
  t.check(!ok, "expected false for out-of-range \"200\\n\"");
  t.check(serial_monitor_input_sketch::myNumber == -1,
          "expected myNumber to remain unchanged on out-of-range input");
  t.check(Serial.logContains("Can't blink that many times. Please type a number from 1 to 100"),
          "expected range-rejection message in log, got: " + Serial.log());
}

void testReadBlinkCountCrlf(TestContext& t) {
  Serial.scheduleBytes(30, "42\r\n", 10);
  bool ok = serial_monitor_input_sketch::readBlinkCount();
  t.check(ok, "expected true for \"42\\r\\n\"");
  t.check(serial_monitor_input_sketch::myNumber == 42,
          "expected myNumber == 42, got " +
              std::to_string(serial_monitor_input_sketch::myNumber));
}

void testReadBlinkCountCrlfWithTrailingSpaces(TestContext& t) {
  Serial.scheduleBytes(30, "42   \r\n", 10);
  bool ok = serial_monitor_input_sketch::readBlinkCount();
  t.check(ok, "expected true for \"42   \\r\\n\"");
  t.check(serial_monitor_input_sketch::myNumber == 42,
          "expected myNumber == 42, got " +
              std::to_string(serial_monitor_input_sketch::myNumber));
}

void testReadBlinkCountEmptyLine(TestContext& t) {
  serial_monitor_input_sketch::myNumber = -1;
  Serial.scheduleBytes(30, "   \r\n", 10);
  bool ok = serial_monitor_input_sketch::readBlinkCount();
  t.check(!ok, "expected false for whitespace-only line");
  t.check(Serial.logContains("Nothing entered. Please type a number (1-100)."),
          "expected empty-input message in log, got: " + Serial.log());
}

void testReadBlinkCountDrainsImmediateTrailingBytes(TestContext& t) {
  // All bytes arrive at t=30 ms, including trailing junk after '\n'.
  Serial.scheduleBytes(30, "7\r\nEXTRA", 0);
  bool ok = serial_monitor_input_sketch::readBlinkCount();
  t.check(ok, "expected true for \"7\\r\\n\" with buffered trailing bytes");
  t.check(serial_monitor_input_sketch::myNumber == 7,
          "expected myNumber == 7, got " +
              std::to_string(serial_monitor_input_sketch::myNumber));
  t.check(Serial.pendingCount() == 0,
          "expected immediate trailing bytes to be drained");
}

}  // namespace

int main() {
  runTest("readColourInput: no bytes arrive -> timeout + re-prompt log",
          testReadColourNoBytesTimeout);
  runTest("readColourInput: partial line -> timeout + Line incomplete log",
          testReadColourPartialLineTimeout);
  runTest("readColourInput: happy path CRLF + surrounding whitespace",
          testReadColourHappyPathCrlfWhitespace);
  runTest("readColourInput: happy path newline before 2s line timeout",
          testReadColourHappyPathNewlineBefore2s);
  runTest("readColourInput: case folding and trailing spaces",
          testReadColourCaseFoldingAndTrailingSpaces);
  runTest("readColourInput: newline after 2s line timeout -> incomplete",
          testReadColourNewlineAfter2sTimesOut);

  runTest("readBlinkCount: no bytes arrive -> returns false",
          testReadBlinkCountNoBytesTimeout);
  runTest("readBlinkCount: partial line -> returns false + Line incomplete log",
          testReadBlinkCountPartialLineTimeout);
  runTest("readBlinkCount: \"42\\n\" -> returns true + myNumber == 42",
          testReadBlinkCountValidNumber);
  runTest("readBlinkCount: \"abc\\n\" -> returns false",
          testReadBlinkCountNonNumeric);
  runTest("readBlinkCount: \"200\\n\" -> returns false + range-rejection log",
          testReadBlinkCountOutOfRange);
  runTest("readBlinkCount: CRLF \"42\\r\\n\" -> returns true + myNumber == 42",
          testReadBlinkCountCrlf);
  runTest("readBlinkCount: CRLF with trailing spaces \"42   \\r\\n\" -> returns true",
          testReadBlinkCountCrlfWithTrailingSpaces);
  runTest("readBlinkCount: whitespace-only line -> returns false + Nothing entered log",
          testReadBlinkCountEmptyLine);
  runTest("readBlinkCount: drains immediate trailing bytes after newline",
          testReadBlinkCountDrainsImmediateTrailingBytes);

  std::cout << "\nSummary: PASS=" << g_pass << " FAIL=" << g_fail << "\n";
  return g_fail == 0 ? 0 : 1;
}
