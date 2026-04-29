#include "Router.hpp"

Router::Router(){}

Router::Router(const Router& other) {

}
Router& Router::operator=(const Router& other){

}

Router::~Router() {
    
}


// The main engine for Track A
void Router::resolveRoute(const HttpRequest& request, const ServerConfig& server){

}
// Getters for Track B to consume
const std::string& Router::getPhysicalPath() const{

}
int Router::getStatusCode() const{

}
const std::string& Router::getRedirectUrl() const{

}