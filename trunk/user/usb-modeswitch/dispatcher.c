/*
 * Copyright (c) 2011-2019 Josua Dietze, usb_modeswitch version 2.6.0
 * Contains code under
 * Copyright (c) 2010 Wojciech A. Koszek <wkoszek@FreeBSD.org>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * $Id$
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "usb_modeswitch_dispatcher_argument_policy.h"

#include <jim.h>

/* RAWSCRIPT is defined to the complete Tcl code in that file: */
#include "dispatcher.h"

#define MAX_ARGSIZE 1024
#define ARGUMENT_LIST_CAPACITY (MAX_ARGSIZE * 4 + 1)

int main(int argc, char **argv)
{
	int i, script_size, retval, accepted_args, header_length;
	int script_exit_status;
	size_t arglist_length, plain_list_length, argument_length;
	char arglist[ARGUMENT_LIST_CAPACITY];

	Jim_Interp *interp;

	arglist[0] = '\0';
	arglist_length = 0;
	plain_list_length = 0;
	accepted_args = 0;

	for (i = 1; i < argc; i++) {
		argument_length = strlen(argv[i]);
		if (argument_length > MAX_ARGSIZE - 4U) {
			fprintf(stderr, "Argument #%d exceeds maximum size; refusing partial dispatch\n", i);
			return EXIT_FAILURE;
		}
		if (plain_list_length > (MAX_ARGSIZE - 4U) - argument_length) {
			fprintf(stderr, "Argument #%d exceeds maximum argument-list size; refusing partial dispatch\n", i);
			return EXIT_FAILURE;
		}
		if (usb_modeswitch_append_tcl_argument(arglist, sizeof(arglist),
						       &arglist_length, argv[i]) != 0) {
			fprintf(stderr, "Argument #%d cannot be serialized safely\n", i);
			return EXIT_FAILURE;
		}
		plain_list_length += argument_length + 3U;
		accepted_args++;
	}

	script_size = sizeof(RAWSCRIPT);
	char code[script_size + sizeof(arglist) + 28];
	header_length = snprintf(code, sizeof(code),
			 "set argv {%s}\nset argc %d\n", arglist, accepted_args);
	if (header_length < 0 || (size_t)header_length >= sizeof(code) ||
	    (size_t)script_size > sizeof(code) - (size_t)header_length) {
		fprintf(stderr, "Could not construct dispatcher script safely\n");
		return EXIT_FAILURE;
	}
	memcpy(code + header_length, RAWSCRIPT, (size_t)script_size);

	/* Create Jim instance */
	interp = Jim_CreateInterp();
	if (interp == NULL) {
		fprintf(stderr, "Could not create interpreter\n");
		return EXIT_FAILURE;
	}

	/* Register base commands, actually implementing Tcl */
	Jim_RegisterCoreCommands(interp);

	/* Initialize any static extensions */
	Jim_InitStaticExtensions(interp);

	/* Evaluate the script that's now in "code" */
	retval = Jim_Eval(interp, code);
	script_exit_status = EXIT_SUCCESS;
	if (retval == JIM_EXIT)
		script_exit_status = Jim_GetExitCode(interp);
	if (retval == JIM_ERR)
		fprintf(stderr, "Evaluation returned error %d\n", retval);
	script_exit_status = usb_modeswitch_dispatcher_eval_exit_status(
		retval, JIM_ERR, JIM_EXIT, script_exit_status,
		EXIT_SUCCESS, EXIT_FAILURE);

	/* Free the interpreter */
	Jim_FreeInterp(interp);
	return script_exit_status;
}
