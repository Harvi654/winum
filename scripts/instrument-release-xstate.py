"""Add the same read-only XState reporting to the Wine exception test on both sides."""

from pathlib import Path
import sys

path = Path(sys.argv[1])
text = path.read_text()
call = "    test_extended_context();\n"
assert text.count(call) == 2
text = text.replace(call, """    trace("XSTATE_PROBE bits=%u EnabledFeatures=%s GetEnabledXStateFeatures=%s\\n",
          (unsigned int)(sizeof(void *) * 8), wine_dbgstr_longlong(get_xstate_config(CONTEXT_NATIVE)->EnabledFeatures),
          wine_dbgstr_longlong(GetEnabledXStateFeatures()));
    winetest_push_context("xstate-extended-context");
    test_extended_context();
    winetest_pop_context();
""")
path.write_text(text)
