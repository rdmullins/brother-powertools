#ifndef EMAIL_ATTACHMENT_H
#define EMAIL_ATTACHMENT_H

/*
 * Save text in ~/Mail/attachments/ for later use by the email composer.
 *
 * prefix: short source label, such as "book" or "wiki"
 * title:  full title used to generate a suggested filename
 * content: complete text to save
 *
 * Returns 1 if saved, 0 if cancelled, or -1 on error.
 */
int save_email_attachment(const char *prefix,
                          const char *title,
                          const char *content);

#endif
