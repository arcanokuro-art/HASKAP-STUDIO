# Interface languages

`interface.txt` contains one UTF-8 message per line. Each row contains the English source followed by the es-MX, ko-KR, zh-CN, ja-JP and fr-FR translations, separated by `|`. Keep source strings unique and retain punctuation. Menu labels may share a source with a command that ends in an ellipsis.

Translate fixed labels at the point where they are displayed. Keep the English command identifiers, product names and user-provided text intact. Missing entries display the English source. The selected locale is stored as `interface_language` and does not control note spelling.

To add a language, register its locale ID and display name, add its catalog column and cover any new script in the text renderer. Changes are confined to presentation and preferences.
