#include <errno.h>
#include <error.h>
#include <fcntl.h>
#include <hurd.h>
#include <hurd/fs.h>
#include <mach/host_info.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

static void
report_online_cpus (void)
{
  host_t host = mach_host_self ();
  host_basic_info_data_t basic;
  mach_msg_type_number_t count = HOST_BASIC_INFO_COUNT;
  error_t err = host_info (host, HOST_BASIC_INFO, (host_info_t) &basic, &count);
  if (err || count != HOST_BASIC_INFO_COUNT || basic.avail_cpus <= 0)
    error (1, err, "read Mach available CPUs");

  host_info_data_t slots;
  count = HOST_INFO_MAX;
  err = host_info (host, HOST_PROCESSOR_SLOTS, slots, &count);
  mach_port_deallocate (mach_task_self (), host);
  if (err || count > HOST_INFO_MAX
      || count != (mach_msg_type_number_t) basic.avail_cpus)
    error (1, err, "Mach available CPUs and online slots disagree");
  printf ("GLIBC-QEMU CPUS %u\n", count);
}

static void
setup_local_sockets (void)
{
  const char node_path[] = "/servers/socket/1";
  const char translator[] = "/hurd/pflocal";
  file_t node = file_name_lookup (node_path, O_NOTRANS, 0);
  if (node == MACH_PORT_NULL)
    {
      if (errno == ENOENT)
        return;
      error (1, errno, "AF_UNIX fixture: lookup %s", node_path);
    }

  error_t err = file_set_translator (node, FS_TRANS_SET, 0, 0,
                                     translator, sizeof (translator),
                                     MACH_PORT_NULL, MACH_MSG_TYPE_COPY_SEND);
  mach_port_deallocate (mach_task_self (), node);
  if (err)
    error (1, err, "AF_UNIX fixture: install %s", translator);

  int sockets[2];
  if (socketpair (AF_UNIX, SOCK_STREAM, 0, sockets) < 0)
    error (1, errno, "AF_UNIX fixture: socketpair");
  close (sockets[0]);
  close (sockets[1]);
  puts ("GLIBC-QEMU FIXTURE AF_UNIX socketpair OK");
}

static void
run_test (char *name)
{
  printf ("GLIBC-QEMU RUN %s\n", name);
  pid_t child = fork ();
  if (child < 0)
    error (1, errno, "fork %s", name);
  if (child == 0)
    {
      char *program;
      if (asprintf (&program, "/glibc-tests/%s", name) < 0)
        error (126, errno, "test program name");
      char *args[] = { program, NULL };
      execv (program, args);
      error (126, errno, "exec %s", program);
    }

  int status;
  while (waitpid (child, &status, 0) < 0)
    if (errno != EINTR)
      error (1, errno, "waitpid %s", name);
  if (WIFEXITED (status))
    printf ("GLIBC-QEMU EXIT %s %d\n", name, WEXITSTATUS (status));
  else if (WIFSIGNALED (status))
    printf ("GLIBC-QEMU SIGNAL %s %d\n", name, WTERMSIG (status));
  else
    error (1, 0, "unexpected wait status for %s", name);
}

int
main (void)
{
  setvbuf (stdout, NULL, _IOLBF, 0);
  report_online_cpus ();
  if (chdir ("/tmp") < 0 || setenv ("TMPDIR", "/tmp", 1) < 0
      || setenv ("LC_ALL", "C", 1) < 0)
    error (1, errno, "prepare test environment");

  int input = open ("/glibc-tests/empty", O_RDONLY);
  if (input < 0 || dup2 (input, STDIN_FILENO) < 0)
    error (1, errno, "redirect test input");
  if (input != STDIN_FILENO)
    close (input);

  setup_local_sockets ();

  FILE *manifest = fopen ("/glibc-tests/manifest", "re");
  if (manifest == NULL)
    error (1, errno, "open test manifest");

  char *name = NULL;
  size_t capacity = 0;
  ssize_t length;
  printf ("GLIBC-QEMU READY\n");
  while ((length = getline (&name, &capacity, manifest)) != -1)
    {
      if (length < 2 || name[length - 1] != '\n')
        error (1, 0, "invalid test manifest");
      name[length - 1] = '\0';
      run_test (name);
    }
  if (ferror (manifest) || !feof (manifest))
    error (1, errno, "read test manifest");
  fclose (manifest);
  free (name);
  printf ("GLIBC-QEMU DONE\n");

  for (;;)
    pause ();
}
