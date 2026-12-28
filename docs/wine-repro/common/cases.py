"""Counts the cases of a test that looks at the screen. AI-assisted (Claude), LGPL-2.1-or-later.

The program says how many cases there will be, "CASES 18", and then numbers them. A run is good only if each of them was measured and passed. A case that
is missing, comes twice, or couldn't be measured makes the run INVALID (exit code 3), which is neither good nor bad. The last line is

   expected=18 observed=18 valid=18 passed=18 failed=0 invalid=0  PASSED | FAILED | INVALID"""


class Cases:
    def __init__(self, expected=0):
        self.expected = expected
        self.results = {}       # number: True, False, or None if it couldn't be measured
        self.reasons = []

    def line(self, text):
        """A line of the program that isn't a case."""
        if text.startswith("CASES "):
            self.expected = int(text.split()[1])
            return
        if text.startswith("RESULT "):      # RESULT NUMBER good|bad|invalid TEXT, when the program itself knows
            _, number, result, name = text.split(" ", 3)
            if result == "invalid": self.invalid(int(number), name, "")
            else: self.judge(int(number), name, result == "good")
            return
        if text.startswith("INVALID"):
            self.reasons.append(text[7:].strip())
        print(text, flush=True)

    def _add(self, number, result):
        if number in self.results:
            self.reasons.append(f"case {number} came twice")
        self.results[number] = result

    def judge(self, number, name, good, details=""):
        self._add(number, bool(good))
        print(f"{name:55} {details}{'' if good else '  BAD'}", flush=True)

    def invalid(self, number, name, why):
        self._add(number, None)
        print(f"{name:55} INVALID {why}", flush=True)

    def finish(self, code=0):
        """Prints the result and returns the exit code. code is the one of the program."""
        values = list(self.results.values())
        passed, failed, invalid = values.count(True), values.count(False), values.count(None)
        if not self.expected:
            self.reasons.append("nobody said how many cases there are")
        if missing := sorted(set(range(1, self.expected + 1)) - set(self.results)):
            self.reasons.append(f"missing cases: {missing}")
        if extra := sorted(set(self.results) - set(range(1, self.expected + 1))):
            self.reasons.append(f"unexpected cases: {extra}")
        if code not in (0, 1):
            self.reasons.append(f"the program ended with {code}")
        for reason in self.reasons:
            print("INVALID", reason)
        verdict = "INVALID" if invalid or self.reasons else "FAILED" if failed or code else "PASSED"
        print(f"expected={self.expected} observed={len(values)} valid={passed + failed} passed={passed} failed={failed} invalid={invalid}  {verdict}", flush=True)
        return {"PASSED": 0, "FAILED": 1, "INVALID": 3}[verdict]
