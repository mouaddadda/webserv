#include "ErrorPageGenerator.hpp"
#include <sstream>

std::string ErrorPageGenerator::generateDefaultPage(int statusCode, std::string statusMessage)
{
  std::ostringstream html;

  html << "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"UTF-8\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\"><title>" << statusCode << "</title>"
       << "<style>"
       << "body{margin:0;height:100vh;display:flex;justify-content:center;align-items:center;background:#050505;color:#fff;font-family:sans-serif;overflow:hidden;background:radial-gradient(circle at center,#111 0%,#050505 100%)}"
       << ".c{text-align:center;animation:f 0.8s ease-out}.h{font-size:12vw;font-weight:900;margin:0;line-height:1;background:linear-gradient(to bottom,#fff,#444);-webkit-background-clip:text;-webkit-text-fill-color:transparent;filter:drop-shadow(0 0 20px rgba(255,255,255,0.1));animation:p 4s infinite ease-in-out}"
       << ".m{font-size:1.5rem;letter-spacing:0.5rem;text-transform:uppercase;color:#555;margin-top:20px;font-weight:300}@keyframes p{0%,100%{transform:scale(1);opacity:0.9}50%{transform:scale(1.05);opacity:1}}@keyframes f{from{opacity:0;transform:translateY(20px)}to{opacity:1;transform:translateY(0)}}"
       << "</style></head><body>"
       << "<div class=\"c\"><div class=\"h\">" << statusCode << "</div><div class=\"m\">" << statusMessage << "</div></div>"
       << "</body></html>";

  return html.str();
}
