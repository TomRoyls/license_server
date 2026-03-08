export type Route = '/' | '/login' | '/apps' | '/licenses' | '/groups';

export interface RouteParams {
  [key: string]: string;
}

export interface RouteMatch {
  route: Route;
  params: RouteParams;
}

const routes: Route[] = ['/', '/login', '/apps', '/licenses', '/groups'];

export function getCurrentRoute(): RouteMatch {
  const hash = window.location.hash.slice(1) || '/';
  const [path, search] = hash.split('?');
  const params: RouteParams = {};

  if (search) {
    new URLSearchParams(search).forEach((value, key) => {
      params[key] = value;
    });
  }

  if (routes.includes(path as Route)) {
    return { route: path as Route, params };
  }

  return { route: '/', params };
}

export function navigate(route: Route, params?: RouteParams) {
  let url = route as string;
  if (params && Object.keys(params).length > 0) {
    const search = new URLSearchParams(params).toString();
    url = `${route}?${search}`;
  }
  window.location.hash = url;
}

export function getQueryParam(key: string): string | null {
  const hash = window.location.hash.slice(1);
  const [_, search] = hash.split('?');
  if (!search) return null;
  const params = new URLSearchParams(search);
  return params.get(key);
}
