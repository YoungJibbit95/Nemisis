"""Remove screenshot-layer notices from combined application stdout."""

import re


SCREENSHOT_NOTICE = re.compile(
    r"screenshot: (?:Queued scree(?:n)?shot for frame: \d+|Saved image: [^\r\n]*?\.ppm[ \t]*"
    r"|Images thread is over|No more frames to capture)(?:\r?\n|\Z)"
)


def strip_screenshot_notices(content):
    # A notice can interrupt a game log token. Its newline belongs to the
    # notice, so remove it too and leave the pieces of the game's line intact.
    return SCREENSHOT_NOTICE.sub("", content)
