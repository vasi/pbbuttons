/* 
 * ---------------------------------------------------------------------------
 * $Id$
 * ---------------------------------------------------------------------------
 * $Log$
 * Revision 1.1  2002/08/13 16:14:47  matthiasgrimm
 * initial upload
 *
 * Revision 1.1  2002/03/17 14:19:39  matthiasgrimm
 * *** empty log message ***
 *
 * Revision 1.1.1.1  2001/12/07 11:31:48  sleemburg
 * Initial CVS import of the unreleased pmud-0.8 to apmud (new project name
 * because of a name clash at sourceforge.net).
 *
 * Revision 1.1  2000/02/09 20:44:20  stephan
 * Initial revision
 *
 * ---------------------------------------------------------------------------
 */
#ifndef HDR_MYTCP_H
#define HDR_MYTCP_H
/*
 * ---------------------------------------------------------------------------
 * public interface
 * ---------------------------------------------------------------------------
 */
int tcp_open(char *, char *, unsigned short);
int tcp_bind(unsigned short);
void tcp_listen(int);
int tcp_read(int, const char *, size_t);
int tcp_write(int, const char *, size_t);
#ifdef __STDC__
int tcp_printf(int, char *, ...);
#else
int tcp_printf();
#endif
int tcp_close(int);

#endif /* HDR_MYTCP_H */
