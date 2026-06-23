#include "AutoIndexGenerator.hpp"

std::string AutoIndexGenerator::generate(const std::string &physicalPath, const std::string &requestPath)
{
  DIR *dir = opendir(physicalPath.c_str());
  if (dir == NULL)
    return "";

  std::ostringstream html;

  html << "<!DOCTYPE html>"
       << "<html lang=\"en\" class=\"dark\">"
       << "<head>"
       << "    <meta charset=\"UTF-8\">"
       << "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
       << "    <title>Index of " << requestPath << " | WebServe</title>"
       << "    <style>"
       << "        :root {"
       << "            --bg: #ffffff; --fg: #000000; --border: #e5e7eb;"
       << "            --primary: hsl(221, 83%, 53%); --primary-fg: #ffffff;"
       << "            --muted: #f3f4f6; --muted-fg: #6b7280;"
       << "            --card: #ffffff;"
       << "        }"
       << "        html.dark {"
       << "            --bg: #050505; --fg: #ffffff; --border: #262626;"
       << "            --primary: hsl(217, 91%, 60%); --primary-fg: #000000;"
       << "            --muted: #1f1f1f; --muted-fg: #a6a6a6;"
       << "            --card: #0a0a0a;"
       << "        }"
       << "        body { background-color: var(--bg); color: var(--fg); font-family: system-ui, -apple-system, sans-serif; margin: 0; min-height: 100vh; display: flex; flex-direction: column; }"

       << "        .nav { display: flex; justify-content: space-between; align-items: center; padding: 0 1rem; height: 3.5rem; border-bottom: 1px solid var(--border); }"

       << "        .nav-btn { display: inline-flex; align-items: center; justify-content: center; height: 2.25rem; padding: 0 0.75rem; border-radius: 0.375rem; border: 1px solid var(--border); color: var(--muted-fg); text-decoration: none; font-size: 0.875rem; font-weight: 500;  }"

       << "        .nav-btn:hover { background-color: var(--muted); color: var(--fg); }"

       << "        .status-txt { font-weight: 600; font-size: 1.125rem; }"

       << "        .main { flex: 1; padding: 2rem 1rem; max-width: 64rem; margin: 0 auto; width: 100%; box-sizing: border-box; }"

       << "        .title { font-size: 1.875rem; font-weight: 700; margin: 0 0 1.5rem 0; word-break: break-all; }"

       << "        .table-container { background-color: var(--card); border: 1px solid var(--border); border-radius: 0.5rem; overflow-x: auto;}"

       << "        table { width: 100%; border-collapse: collapse; text-align: left; font-size: 0.875rem; }"

       << "        th { padding: 1rem; border-bottom: 1px solid var(--border); color: var(--muted-fg); font-weight: 500; white-space: nowrap; }"

       << "        td { padding: 1rem; border-bottom: 1px solid var(--border); color: var(--fg); white-space: nowrap; }"

       << "        tr:last-child td { border-bottom: none; }"

       << "        tr:hover td { background-color: var(--muted); }"

       << "        a { color: var(--primary); text-decoration: none; font-weight: 500; }"

       << "        a:hover { text-decoration: underline; opacity: 0.9; }"

       << "        .icon { margin-right: 0.75rem; color: var(--muted-fg); display: inline-flex; align-items: center; vertical-align: bottom; }"

       << "    </style>"

       << "    <script>"
       << "        window.onload = function() {"
       << "            var cookies = document.cookie.split(';');"
       << "            var theme = 'dark'; "
       << "            for (var i = 0; i < cookies.length; i++) {"
       << "                var c = cookies[i].trim().split('=');"
       << "                if (c[0] === 'theme') { theme = c[1]; break; }"
       << "            }"
       << "            if (theme === 'light') { document.documentElement.classList.remove('dark'); }"
       << "            else { document.documentElement.classList.add('dark'); }"
       << "        };"
       << "    </script>"
       << "</head>"
       << "<body>"
       << "    <main class=\"main\">"
       << "        <h1 class=\"title\">Index of " << requestPath << "</h1>"
       << "        <div class=\"table-container\">"
       << "            <table>"
       << "                <thead>"
       << "                    <tr>"
       << "                        <th>Name</th>"
       << "                    </tr>"
       << "                </thead>"
       << "                <tbody>";

  if (requestPath != "/")
  {
    std::string backSvg = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"20\" height=\"20\" viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\" stroke-linecap=\"round\" stroke-linejoin=\"round\"><path d=\"M9 14 4 9l5-5\"/><path d=\"M4 9h10.5a5.5 5.5 0 0 1 5.5 5.5a5.5 5.5 0 0 1-5.5 5.5H11\"/></svg>";

    html << "<tr>"
         << "    <td><a href=\"../\" style=\"display: flex; align-items: center; text-decoration: none;\" >   <span class=\"icon\">" << backSvg << "</span>  ../ </a> </td>"
         << "</tr>";
  }

  struct dirent *entry;

  while ((entry = readdir(dir)) != NULL)
  {
    std::string fileName = entry->d_name;

    if (fileName == "." || fileName == "..")
      continue;

    std::string fullFilePath = physicalPath;

    if (fullFilePath[fullFilePath.length() - 1] != '/')
      fullFilePath += "/";

    fullFilePath += fileName;

    bool isDir = isDirectory(fullFilePath);

    std::string displayName = fileName + (isDir ? "/" : "");

    std::string folderSvg = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"20\" height=\"20\" viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\" stroke-linecap=\"round\" stroke-linejoin=\"round\"><path d=\"M20 20a2 2 0 0 0 2-2V8a2 2 0 0 0-2-2h-7.9a2 2 0 0 1-1.69-.9L9.6 3.9A2 2 0 0 0 7.93 3H4a2 2 0 0 0-2 2v13a2 2 0 0 0 2 2Z\"/></svg>";
    std::string fileSvg = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"20\" height=\"20\" viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\" stroke-linecap=\"round\" stroke-linejoin=\"round\"><path d=\"M6 22a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h8a2.4 2.4 0 0 1 1.704.706l3.588 3.588A2.4 2.4 0 0 1 20 8v12a2 2 0 0 1-2 2z\"/><path d=\"M14 2v5a1 1 0 0 0 1 1h5\"/></svg>";

    std::string icon = isDir ? folderSvg : fileSvg;

    html << " <tr> <td> <a href=\"  " << displayName << "  \" style=\"display: flex; align-items: center; text-decoration: none;\">  "
         << "<span class=\"icon\">" << icon << "</span> " << displayName << " </a> </td> </tr> ";
  }

  closedir(dir);

  html << "</tbody> </table> </div> </main> </body> </html>";

  return html.str();
}
