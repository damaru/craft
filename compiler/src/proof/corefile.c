#define _POSIX_C_SOURCE 200809L
#include "corefile.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "codes.h"
#include "proof.h"

int core_file_write(const ProofCx *pcx, const ProofResult *res, const char *path) {
    FILE *fp;

    if (!pcx || !res || !path)
        return -1;
    fp = fopen(path, "wb");
    if (!fp)
        return -1;
    proof_dump_core(pcx, res, fp);
    if (fclose(fp) != 0)
        return -1;
    return 0;
}

static Obl *find_obl_by_name(ProofCx *pcx, ProofResult *res, const char *name) {
    uint32_t i;

    for (i = 0; i < res->nobls; i++) {
        const char *nm = res->obls[i].name ? intern_str(pcx->in, res->obls[i].name, NULL) : NULL;
        if (nm && strcmp(nm, name) == 0)
            return &res->obls[i];
    }
    return NULL;
}

/* Spawn `judge` on `core_path`, parse its stdout verdict lines, clear
 * `main_only` for every law confirmed by `judge`, and report E_509 on any
 * disagreement or rejection. */
int judge_run(ProofCx *pcx, const char *judge_bin, const char *core_path,
              const char *prelude_path, ProofResult *res) {
    int pipefd[2];
    pid_t pid;
    FILE *fp;
    char line[512];
    int status = 0;
    bool all_check = false;
    bool disagreement = false;

    if (!pcx || !judge_bin || !core_path || !res)
        return -1;
    if (pipe(pipefd) != 0)
        return -1;

    pid = fork();
    if (pid < 0) {
        close(pipefd[0]);
        close(pipefd[1]);
        return -1;
    }
    if (pid == 0) {
        const char *argv[8];
        int argc = 0;
        close(pipefd[0]);
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[1]);
        argv[argc++] = judge_bin;
        if (prelude_path) {
            argv[argc++] = "--prelude";
            argv[argc++] = prelude_path;
        }
        if (pcx->opt && pcx->opt->require == GL_PROVED_STRICT)
            argv[argc++] = "--require=proved-strict";
        argv[argc++] = core_path;
        argv[argc] = NULL;
        execv(judge_bin, (char *const *)argv);
        _exit(127);
    }

    close(pipefd[1]);
    fp = fdopen(pipefd[0], "r");
    if (!fp) {
        close(pipefd[0]);
        waitpid(pid, &status, 0);
        return -1;
    }

    while (fgets(line, sizeof line, fp)) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (strncmp(line, "law ", 4) == 0) {
            char *colon = strstr(line + 4, ": ");
            if (colon) {
                *colon = '\0';
                {
                    const char *lname = line + 4;
                    const char *verdict = colon + 2;
                    Obl *o = find_obl_by_name(pcx, res, lname);
                    if (strcmp(verdict, "ok") == 0) {
                        if (o)
                            o->main_only = 0;
                    } else {
                        disagreement = true;
                        if (pcx->dg) {
                            diag_add(pcx->dg, SEV_ERROR, E_509, o ? o->at : (Pos){ 0, 0 },
                                     "judge rejected law `%s`: %s", lname, verdict);
                        }
                    }
                }
            }
        } else if (strcmp(line, "ALL PROOFS CHECK") == 0) {
            all_check = true;
        } else if (strcmp(line, "SOME PROOFS FAIL") == 0) {
            disagreement = true;
        }
    }
    fclose(fp);
    waitpid(pid, &status, 0);

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0 || !all_check || disagreement) {
        if (!disagreement && pcx->dg) {
            diag_add(pcx->dg, SEV_ERROR, E_509, (Pos){ 0, 0 },
                     "judge failed to confirm core file `%s`", core_path);
        }
        return 1;
    }
    return 0;
}
