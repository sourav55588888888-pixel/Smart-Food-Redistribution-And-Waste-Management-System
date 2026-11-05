#pragma once
#include "httplib.h"
#include "app/application.h"

void registerFoodsRoutes(httplib::Server& server, App& app);
void registerNgosRoutes(httplib::Server& server, App& app);
void registerOrdersRoutes(httplib::Server& server, App& app);
void registerPredictionRoutes(httplib::Server& server, App& app);
void registerGraphRoutes(httplib::Server& server, App& app);
void registerDashboardRoutes(httplib::Server& server, App& app);
