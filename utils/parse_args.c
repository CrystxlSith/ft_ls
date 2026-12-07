#include "ft_ls.h"


static void usage_error(t_options *opts) {
    ft_putstr_fd("usage: ft_ls [-Ralrt] [file ...]\n", 2);
    free(opts->paths);
    exit(2);
}

void    set_options(int c, t_options *opts) {

    switch (c)
    {
        default:
            ft_putstr_fd("ft_ls: invalid option -- '", 2);
            ft_putchar_fd(c, 2);
            ft_putstr_fd("'\n", 2);
            usage_error(opts);
            break;
        case 'l': opts->l = 1; break;
        case 'R': opts->R = 1; break;
        case 'r': opts->r = 1; break;
        case 't': opts->t = 1; break;
        case 'a': opts->a = 1; break;
    }
}

void    parseArgs(int ac, char const *str[], t_options *opts) {
    
    ft_memset(opts, 0, sizeof(t_options));
    opts->paths = malloc(sizeof(char *) * ac);
    int i = 1;
    int j;
    int p = 0;
    int end_of_opts = 0;
    while (str[i])
    {
        if (!end_of_opts && str[i][0] == '-' && str[i][1] == '-'
            && str[i][2] == '\0')
            end_of_opts = 1;
        else if (!end_of_opts && str[i][0] == '-' && str[i][1] == '-') {
            ft_putstr_fd("ft_ls: unrecognized option '", 2);
            ft_putstr_fd((char *)str[i], 2);
            ft_putstr_fd("'\n", 2);
            usage_error(opts);
        }
        else if (!end_of_opts && str[i][0] == '-' && str[i][1]) {
            j = 1;
            while (str[i][j])
            {
                set_options(str[i][j], opts);
               j++;
            }
            
        }
        else {
            opts->paths[p] = str[i];
            p++;
        }

        i++;
    }
    if (p == 0)
        opts->paths[p] = ".";
    opts->paths[p] = NULL;
}