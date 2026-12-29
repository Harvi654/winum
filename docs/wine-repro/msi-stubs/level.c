/* Does asking for the level of the user interface with INSTALLUILEVEL_NOCHANGE change it? measure8.c saw the flags
 * go away after the first question. Nothing is installed.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#include <windows.h>
#include <msi.h>
#include <stdio.h>

int main(void)
{
    static const int levels[] = {2, 3, 4, 5, 67, 131, 195, 258, 323};
    unsigned int i;

    for (i = 0; i < sizeof(levels) / sizeof(levels[0]); i++)
    {
        MsiSetInternalUI(levels[i], NULL);
        printf("set %d, asked", levels[i]);
        printf(" %d", MsiSetInternalUI(INSTALLUILEVEL_NOCHANGE, NULL));
        printf(" %d", MsiSetInternalUI(INSTALLUILEVEL_NOCHANGE, NULL));
        printf(" %d\n", MsiSetInternalUI(INSTALLUILEVEL_NOCHANGE, NULL));
    }
    return 0;
}
