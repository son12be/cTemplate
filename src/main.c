#include <linux/limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "compile.h"
#include "err.h"
#include "main_info.h"
#include "misc.h"
#include "parse.h"

struct data_t data;

/* bro meson is so much better wtf */

int
main(int argc, char **argv)
{
  arg_init(argc, argv);

  memset(&data, 0, sizeof(data));
  data.threads = 1;

  uint8_t flags = 0u;
  int opt;
  while ((opt = getopt(argc, argv, "j:frdl:q")) != -1)
  {
    switch (opt)
    {
    case 'j':
      data.threads = atoi(optarg);
      if (data.threads < 1)
      {
        fprintf(stderr, "\"%s\" is not a valid argument for -j \n", optarg);
        return -1;
      }
      break;
    case 'f':
      flags |= OPTCOMP_FORCE;
      break;
    case 'r':
      flags |= OPTRUN;
      break;
    case 'l':
      data.label = optarg;
      break;
    case 'q':
      flags |= OPTQUIET;
      break;
    case 'd':
      flags |= OPTDEL;
      break;
    case '?':
      return -1;
      break;
    }
  }

  FAIL_GOTO(parse_template() < 0, err);

  if (data.pre_cc)
  {
    if (data.label)
    {
      char cmd[strlen(data.pre_cc) + strlen(data.label) + 4];
      snprintf(cmd, sizeof(cmd), "%s \"%s\"", data.pre_cc, data.label);
      exec_cmd(cmd);
    }
    else
    {
      exec_cmd(data.pre_cc);
    }
  }

  FAIL_GOTO(compile(&data, flags) < 0, err);

  if (data.pst_cc)
  {
    char cmd[strlen(data.pst_cc) + strlen(data.label) + 4];
    snprintf(cmd, sizeof(cmd), "%s \"%s\"", data.pst_cc, data.label);
    exec_cmd(cmd);
  }

  if (flags & OPTRUN)
  {
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "./%s/%s/%s", data.builddir, data.label,
             data.name);

    FAIL_GOTO(run_pst_cc_bin(path, data.run_args, data.run_env) < 0, err);
  }

  destroy_data();
  return 0;

err:
  destroy_data();
  return report_err();
}
